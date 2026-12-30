// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Window.h"

namespace Loom
{
    struct ApplicationQuitRequestedEvent {};
    struct WindowCloseRequestedEvent{ WindowID windowID; };
    struct WindowGainedFocusEvent { WindowID windowID; };
    struct WindowLostFocusEvent { WindowID windowID; };
    //struct WindowResizedEvent { uint32 Width, Height; };
}

