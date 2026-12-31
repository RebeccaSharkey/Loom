// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "Core/Application.h"

// Dependencies
#include <chrono>
#include <memory>
#include <stdexcept>

// Public Sources
#include "Core/ApplicationEvents.h"
#include "Core/Time.h"
#include "Core/Paths.h"
#include "Window/WindowEvents.h"
#include "Window/Window.h"

// Private Sources
#include "../Utilities/PlatformUtils.h"

namespace Loom
{
    Application* Application::Instance = nullptr;
    bool Application::bPackagedContent = false;

    Application::Application(const ApplicationSpecification& spec)
        : Specification(spec)
    {
        Paths::Initialize(spec.Name, bPackagedContent ? "" : spec.DevelopmentContentRoot, spec.PackagedContentRoot);
        if (!Log::Init())
        {
            throw std::runtime_error("Loom: logging initialization failed");
        }

        LOOM_LOG_NOTICE("Loom", "Starting Loom Engine...");
        LOOM_LOG_NOTICE("Paths", "Content: %s", Paths::Content().string().c_str());
        LOOM_LOG_NOTICE("Paths", "User data: %s", Paths::UserData().string().c_str());
        LOOM_LOG_NOTICE("Paths", "Logs: %s", Paths::Logs().string().c_str());

        LOOM_ASSERT(!Instance, "Application already exists");
        Instance = this;

        Platform = std::make_unique<PlatformContext>();

        MainWindow.reset(Window::Create(Specification.WindowSpec));
        LOOM_ASSERT(MainWindow, "Application::Application - Failed to create window");
        BindEvents();

        // TODO: Init Renderer
    }

    Application::~Application()
    {
        ApplicationEvents.UnsubscribeAll();

        // TODO: Shutdown Renderer
        MainWindow.reset();
        Platform.reset();

        Instance = nullptr;

        LOOM_LOG_NOTICE("Loom", "Shutting down Loom Engine...");

        Log::Flush();
        Log::Shutdown();
    }

    void Application::Run()
    {
        auto lastFrameTime = std::chrono::high_resolution_clock::now();

        OnStart();

        while (bIsRunning)
        {
            // Time
            // TODO: Maybe swap for SDL time?
            auto currentTime = std::chrono::high_resolution_clock::now();
            const double deltaTime = std::chrono::duration<double>(currentTime - lastFrameTime).count();
            lastFrameTime = currentTime;
            Time::UpdateTime(deltaTime);

            // TODO: Begin the input frame here, before polling devices.
            Platform->PollEvents();

            // Flush Events (A.K.A actually deliver events)
            EventBus::Flush();

            // Exit before updating game, if events stopped game.
            if (!bIsRunning)
            {
                break;
            }

            OnUpdate(static_cast<float>(deltaTime));
        }

        OnShutdown();
    }

    void Application::BindEvents()
    {
        const WindowID mainWindowID = MainWindow->GetID();
        ApplicationEvents.Subscribe<WindowCloseRequestedEvent>(
            [this, mainWindowID](const WindowCloseRequestedEvent& event)
            {
                if (event.WindowID == mainWindowID)
                {
                    RequestExit();
                }
            },
            EventPriority::Engine);

        ApplicationEvents.Subscribe<ApplicationQuitRequestedEvent>([this](const ApplicationQuitRequestedEvent&)
                                                                   {
                                                                       RequestExit();
                                                                   },
                                                                   EventPriority::Engine);
    }
} // namespace Loom
