// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "Core/Time.h"

namespace Loom
{
    double Time::DeltaTime = 0.f;
    double Time::TotalTime = 0.f;
    uint64 Time::FrameCount = 0;

    float Time::GetDeltaTime()
    {
        return static_cast<float>(DeltaTime);
    }

    double Time::GetTotalTime()
    {
        return TotalTime;
    }

    uint64 Time::GetFrameCount()
    {
        return FrameCount;
    }

    void Time::UpdateTime(double deltaTime)
    {
        DeltaTime = deltaTime;
        TotalTime += deltaTime;
        FrameCount++;
    }
} // namespace Loom
