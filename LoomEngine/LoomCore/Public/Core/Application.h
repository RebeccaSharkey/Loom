// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "LoomEngine.h"
#include "Events/EventSink.h"
#include "Window/Window.h"

int main(int argc, char** argv);

namespace Loom
{
    class Window;
    struct PlatformContext;

    struct ApplicationSpecification
    {
        std::string Name = "Loom Application";
        WindowSpecification WindowSpec;
        std::string DevelopmentContentRoot;
        std::string PackagedContentRoot = "Content";

        ApplicationSpecification(const std::string& name = "Loom Application",
                                 const WindowSpecification& windowSpec = WindowSpecification())
            : Name(name), WindowSpec(windowSpec)
        {
        }
    };

    class Application
    {
        friend int ::main(int argc, char** argv);
        static Application* Instance;

    public:
        explicit Application(const ApplicationSpecification& spec = ApplicationSpecification());
        virtual ~Application();

        virtual void OnStart() {}
        virtual void OnUpdate(const float deltaTime) {}
        virtual void OnShutdown() {}
        void RequestExit() { bIsRunning = false; }
        static bool bPackagedContent;

    private:
        bool bIsRunning = true;
        ApplicationSpecification Specification;
        std::unique_ptr<PlatformContext> Platform;
        std::unique_ptr<Window> MainWindow;
        EventSink ApplicationEvents;

        void Run();
        void BindEvents();
    };

    // To be defined in the client (Editor, Game, App...)
    Application* CreateApplication();
} // namespace Loom
