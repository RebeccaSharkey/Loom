// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Core/Types.h"
#include "EventType.h"

namespace Loom
{
    class EventHandle
    {
    public:
        EventHandle() = default;
        EventHandle(EventID eventID, uint32 index, uint32 generation)
            : ID(eventID), Index(index), Generation(generation)
        {
        }

        bool IsValid() const { return Generation != 0; }
        void Invalidate() { Generation = 0; }

        EventID GetEventID() const { return ID; }
        uint32 GetIndex() const { return Index; }
        uint32 GetGeneration() const { return Generation; }

    private:
        EventID ID = 0;
        uint32 Index = 0;
        uint32 Generation = 0;
    };
} // namespace Loom
