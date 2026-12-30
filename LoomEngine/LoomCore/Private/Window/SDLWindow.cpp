// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "SDLWindow.h"
#include "SDL3/SDL.h"

namespace Loom
{
    Window *Window::Create(const WindowSpecification &spec)
    {
        return new SDLWindow(spec);
    }

    SDLWindow::SDLWindow(const WindowSpecification &spec)
    {
        CreateSDLWindow(spec);
    }

    SDLWindow::~SDLWindow()
    {
        window.reset();
    }

    void SDLWindow::CreateSDLWindow(const WindowSpecification &spec)
    {
        //TODO - Take in flags from spec, maybe...? I could make an enum and then convert that enum to flags with the utils

        window.reset(SDL_CreateWindow(spec.Title.c_str(), spec.Width, spec.Height, 0));
        LOOM_VERIFY(window.get(), SDL_GetError());

        if (!SDL_SetHint(SDL_HINT_RENDER_VSYNC, spec.VSync ? "1" : "0"))
        {
            LOOM_LOG_WARNING("Window", "Failed to Enable V-SYNC");
        }
    }

    WindowID SDLWindow::GetID() const
    {
        // Forcing Static Cast they are both uint32_t
        return static_cast<WindowID>(SDL_GetWindowID(window.get()));
    }

    void SDLWindow::OnUpdate()
    {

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

    void SDLWindow::SetVSync(bool enabled)
    {

    }

    bool SDLWindow::IsVSync() const
    {
        return false;
    }
}
