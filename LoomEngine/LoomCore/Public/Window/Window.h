// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "LoomEngine.h"

namespace Loom
{
    struct WindowSpecification
    {
        std::string Title;
        uint32 Width;
        uint32 Height;
        bool bVSync;

        WindowSpecification(const std::string& title = "Loom Engine", const uint32 width = 1280,
                            const uint32 height = 720, const bool bInVSync = true)
            : Title(title), Width(width), Height(height), bVSync(bInVSync)
        {
        }
    };

    struct WindowID
    {
        uint32 Value = 0;

        bool operator==(const WindowID&) const = default;
    };

    // Interface for desktop window
    class Window
    {
    public:
        static Window* Create(const WindowSpecification& spec = WindowSpecification());
        virtual ~Window() = default;

        virtual WindowID GetID() const = 0;

        virtual uint32 GetWidth() const = 0;
        virtual void SetWidth(uint32 width) = 0;

        virtual uint32 GetHeight() const = 0;
        virtual void SetHeight(uint32 height) = 0;

        virtual void SetVSync(bool bEnabled) = 0;
        virtual bool IsVSync() const = 0;
    };
} // namespace Loom
