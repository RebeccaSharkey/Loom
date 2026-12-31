// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "SDLWindow.h"
#include "SDL3/SDL.h"

namespace Loom
{
    Window* Window::Create(const WindowSpecification& spec)
    {
        return new SDLWindow(spec);
    }

    SDLWindow::SDLWindow(const WindowSpecification& spec)
    {
        CreateSDLWindow(spec);
    }

    SDLWindow::~SDLWindow()
    {
        WindowHandle.reset();
    }

    void SDLWindow::CreateSDLWindow(const WindowSpecification& spec)
    {
        // TODO - Take in flags from spec, maybe...? I could make an enum and then convert that enum to flags with the utils

        WindowHandle.reset(SDL_CreateWindow(spec.Title.c_str(), spec.Width, spec.Height, 0));
        LOOM_VERIFY(WindowHandle.get(), SDL_GetError());

        if (!SDL_SetHint(SDL_HINT_RENDER_VSYNC, spec.bVSync ? "1" : "0"))
        {
            LOOM_LOG_WARNING("Window", "Failed to Enable V-SYNC");
        }
    }

    WindowID SDLWindow::GetID() const
    {
        return WindowID{SDL_GetWindowID(WindowHandle.get())};
    }

    void SDLWindow::SetWidth(uint32 width)
    {
    }

    uint32 SDLWindow::GetWidth() const
    {
        return 0;
    }

    void SDLWindow::SetHeight(uint32 height)
    {
    }

    uint32 SDLWindow::GetHeight() const
    {
        return 0;
    }

    void SDLWindow::SetVSync(bool bEnabled)
    {
    }

    bool SDLWindow::IsVSync() const
    {
        return false;
    }
} // namespace Loom
