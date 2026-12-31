// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Window.h"

namespace Loom
{
    struct WindowCloseRequestedEvent
    {
        Loom::WindowID WindowID;
    };
    struct WindowGainedFocusEvent
    {
        Loom::WindowID WindowID;
    };
    struct WindowLostFocusEvent
    {
        Loom::WindowID WindowID;
    };
} // namespace Loom
