#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FWidget;
    class FTheme;

    enum class EExitPolicy
    {
        //! Exit when the last top-level window closes.
        OnLastWindowClosed,
        //! Keep running without windows, until RequestExit() or the OS asks to quit. For tray and background apps.
        Explicit
    };

    class FUSIONWIDGETS_API FApplication
    {
    public:

		FApplication(int argc, char** argv);

		void SetPlatformBackend(IFPlatformBackend* platformBackend) { m_PlatformBackend = platformBackend; }

		void SetRenderBackend(IFRenderBackend* renderBackend) { m_RenderBackend = renderBackend; }

        Ref<FApplicationInstance> GetMainApplication() const { return m_MainApplication; }

        template<class TWidget, class... TArgs>
        TWidget& CreateMainWindow(TArgs&&... args) requires TFIsDerivedClass<FWidget, TWidget>::Value
		{
            Ref<TWidget> ptr = NewObject<TWidget>(nullptr, std::forward<TArgs>(args)...);
            m_MainWindow = ptr;
            return *ptr;
		}

        Ref<FTheme> CreateMainTheme();

        template<class TTheme> requires TFIsDerivedClass<FTheme, TTheme>::Value
        [[maybe_unused]] Ref<TTheme> SetTheme()
        {
            Ref<TTheme> theme = NewObject<TTheme>(nullptr);
            m_bThemeNeedsInit = true;
            m_MainTheme = theme;
            return theme;
        }

    	void SetInitialWindowSize(int width, int height)
    	{
    		m_InitialWindowSize = { width, height };
    	}

        void SetDefaultWindowConfig(const FPlatformWindowInfo& windowConfig)
    	{
    	    m_DefaultWindowConfig = windowConfig;
    	}

        //! @brief Decides whether closing windows can end Run(). RequestExit() and an OS quit always do.
        void SetExitPolicy(EExitPolicy policy) { m_ExitPolicy = policy; }

        EExitPolicy GetExitPolicy() const { return m_ExitPolicy; }

        int Run();

    private:

        bool ShouldExit() const;

        Ref<FWidget> m_MainWindow;
        FVec2i m_InitialWindowSize = FVec2i(1200, 900);
        EExitPolicy m_ExitPolicy = EExitPolicy::OnLastWindowClosed;

        FPlatformWindowInfo m_DefaultWindowConfig = {
            .Maximised = false,
            .Fullscreen = false,
            .Resizable = true,
            .Hidden = false,
            .TitleBarStyle = ETitleBarStyle::Default,
            .OpenCentered = true,
            .WindowFlags = EPlatformWindowFlags::None
        };

		Ref<FApplicationInstance> m_MainApplication;
        Ref<FTheme> m_MainTheme;
        bool m_bThemeNeedsInit = false;

		IFRenderBackend* m_RenderBackend = nullptr;
		IFPlatformBackend* m_PlatformBackend = nullptr;

    };
    
} // namespace Fusion
