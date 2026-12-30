// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "PlatformUtils.h"

#include "Core/ApplicationEvents.h"
#include "Core/Assert.h"
#include "Events/EventBus.h"
#include "Window/WindowEvents.h"

#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"

Loom::PlatformContext::PlatformContext()
{
    SDL_SetMainReady();
    LOOM_VERIFY(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS), SDL_GetError());
    LOOM_LOG_QUIET("Platform", "Platform Initialised" );
}

Loom::PlatformContext::~PlatformContext()
{
    SDL_Quit();
    LOOM_LOG_QUIET("Platform", "Platform shut down" );
}

void Loom::PlatformContext::PollEvents()
{
    LOOM_ASSERT(SDL_IsMainThread(), "Platform events must be polled on the video thread");
    SDL_Event event{};

    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
        case SDL_EVENT_QUIT:
            EventBus::Enqueue(ApplicationQuitRequestedEvent{});
            break;

        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            EventBus::Enqueue(WindowCloseRequestedEvent{WindowID{event.window.windowID}});
            break;

        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            EventBus::Enqueue(WindowGainedFocusEvent{WindowID{event.window.windowID}});
            break;

        case SDL_EVENT_WINDOW_FOCUS_LOST:
            EventBus::Enqueue(WindowLostFocusEvent{WindowID{event.window.windowID}});
            break;

        default:
            break;
        }
    }
}

void Loom::PlatformDestroyer::operator()(SDL_Window* window) const
{
    if (window)
    {
        SDL_DestroyWindow(window);
    }
}
