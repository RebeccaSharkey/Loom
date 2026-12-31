// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "Events/EventBus.h"

#include <algorithm>
#include <utility>

namespace Loom
{
    void EventBus::Unsubscribe(const EventHandle& handle)
    {
        if (!handle.IsValid())
        {
            return;
        }

        std::lock_guard lock(GetListenerMutex());

        auto it = GetChannels().find(handle.GetEventID());
        if (it == GetChannels().end())
        {
            return;
        }

        Channel& channel = it->second;
        if (handle.GetIndex() >= channel.Slots.size())
        {
            return;
        }

        Slot& slot = channel.Slots[handle.GetIndex()];
        if (slot.Generation != handle.GetGeneration())
        {
            return;
        }

        KillSlot(handle.GetEventID(), channel, handle.GetIndex());
    }

    void EventBus::UnsubscribeAll()
    {
        std::lock_guard lock(GetListenerMutex());
        LOOM_ASSERT(GetDispatcherDepth() == 0, "UnsubscribeAll() called from inside a listener");

        if (GetDispatcherDepth() > 0)
        {
            return;
        }

        GetChannels().clear();
        GetPendingFrees().clear();
    }

    void EventBus::Flush()
    {
        std::vector<QueuedEvent> queue;
        {
            std::lock_guard lock(GetQueueMutex());
            std::swap(queue, GetQueue());
        }

        for (const auto& event : queue)
        {
            InternalBroadcast(event.ID, event.Data.get());
        }
    }

    size_t EventBus::GetListenerCount(EventID id)
    {
        std::lock_guard lock(GetListenerMutex());

        auto it = GetChannels().find(id);
        if (it == GetChannels().end())
        {
            return 0;
        }

        size_t count = 0;
        for (const Slot& slot : it->second.Slots)
        {
            if (slot.IsActive())
            {
                ++count;
            }
        }

        return count;
    }

    std::unordered_map<EventID, EventBus::Channel>& EventBus::GetChannels()
    {
        static std::unordered_map<EventID, Channel> channels;
        return channels;
    }

    std::recursive_mutex& EventBus::GetListenerMutex()
    {
        static std::recursive_mutex listenerMutex;
        return listenerMutex;
    }

    int& EventBus::GetDispatcherDepth()
    {
        static int dispatchCount = 0;
        return dispatchCount;
    }

    std::vector<std::pair<EventID, uint32>>& EventBus::GetPendingFrees()
    {
        static std::vector<std::pair<EventID, uint32>> pendingFrees;
        return pendingFrees;
    }

    std::vector<QueuedEvent>& EventBus::GetQueue()
    {
        static std::vector<QueuedEvent> queue;
        return queue;
    }

    std::mutex& EventBus::GetQueueMutex()
    {
        static std::mutex queueMutex;
        return queueMutex;
    }

    EventHandle EventBus::InternalSubscribe(EventID eventID, EventCallback function, EventPriority priority)
    {
        std::lock_guard lock(GetListenerMutex());

        Channel& channel = GetChannels()[eventID];
        uint32 index;
        if (!channel.FreeList.empty())
        {
            index = channel.FreeList.back();
            channel.FreeList.pop_back();
        }
        else
        {
            index = static_cast<uint32>(channel.Slots.size());
            channel.Slots.emplace_back();
        }

        Slot& slot = channel.Slots[index];
        slot.Generation += 1;
        slot.Callback = std::move(function);
        slot.Priority = priority;

        channel.Order.push_back(index);
        channel.bOrderDirty = true;

        return EventHandle(eventID, index, slot.Generation);
    }

    void EventBus::InternalBroadcast(EventID eventID, const void* data)
    {
        std::lock_guard lock(GetListenerMutex());

        auto it = GetChannels().find(eventID);
        if (it == GetChannels().end())
        {
            return;
        }

        Channel& channel = it->second;

        if (channel.bOrderDirty && GetDispatcherDepth() == 0)
        {
            std::stable_sort(channel.Order.begin(), channel.Order.end(),
                             [&channel](uint32 a, uint32 b)
                             {
                                 return channel.Slots[a].Priority < channel.Slots[b].Priority;
                             });

            channel.bOrderDirty = false;
        }

        const size_t count = channel.Order.size();

        ++GetDispatcherDepth();

        EventContext context;

        for (size_t i = 0; i < count; ++i)
        {
            Slot& slot = channel.Slots[channel.Order[i]];

            if (!slot.IsActive())
            {
                continue;
            }

            slot.Callback(data, context);

            if (context.bHandled)
            {
                break;
            }
        }

        --GetDispatcherDepth();

        if (GetDispatcherDepth() == 0)
        {
            auto& pending = GetPendingFrees();
            for (const auto& [pendingID, pendingIndex] : pending)
            {
                auto channelIt = GetChannels().find(pendingID);
                if (channelIt != GetChannels().end())
                {
                    ReclaimSlot(channelIt->second, pendingIndex);
                }
            }
            pending.clear();
        }
    }

    void EventBus::KillSlot(EventID eventID, Channel& channel, uint32 index)
    {
        Slot& slot = channel.Slots[index];
        slot.Generation += 1;

        if (GetDispatcherDepth() > 0)
        {
            GetPendingFrees().emplace_back(eventID, index);
        }
        else
        {
            ReclaimSlot(channel, index);
        }
    }

    void EventBus::ReclaimSlot(Channel& channel, uint32 index)
    {
        channel.Slots[index].Callback = nullptr;

        channel.Order.erase(
            std::remove(channel.Order.begin(), channel.Order.end(), index),
            channel.Order.end());

        channel.FreeList.push_back(index);
    }
} // namespace Loom
