#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#if FUSION_USE_SDL3
#include <Fusion/SDL3Platform.h>
#endif

#if FUSION_USE_VULKAN
#include <Fusion/VulkanRenderer.h>
#endif

namespace Fusion
{
	// Longest wait when nothing is drawn. Timers can fire this late.
	static constexpr u32 kIdleWaitMs = 50;

	FApplication::FApplication([[maybe_unused]] int argc, [[maybe_unused]] char** argv)
	{
		m_MainApplication = new FApplicationInstance("FusionApplication");
	}

	Ref<FTheme> FApplication::CreateMainTheme()
	{
		m_MainTheme = NewObject<FTheme>(nullptr);
		return m_MainTheme;
	}

	int FApplication::Run()
	{
		if (m_PlatformBackend == nullptr)
		{
#if FUSION_USE_SDL3
			m_PlatformBackend = new FSDL3PlatformBackend();
#else
			FUSION_LOG_ERROR("Backend", "No platform backend specified and no default available.");
			return -1;
#endif
		}

		if (m_RenderBackend == nullptr)
		{
#if FUSION_USE_VULKAN
			m_RenderBackend = new Vulkan::FVulkanRenderBackend(m_PlatformBackend);
#else
			FUSION_LOG_ERROR("Backend", "No render backend specified and no default available.");
			return -1;
#endif
		}

		int returnCode = 0;

		// TODO: FApplication::Run() implementation is subject to change. It is for samples only for now.

		if (m_MainTheme)
		{
			if (m_bThemeNeedsInit)
			{
				m_MainTheme->InitVariables();
				m_MainTheme->InitStyles();
			}

			m_MainApplication->SetRootTheme(m_MainTheme);
		}

		const bool initialized = m_MainApplication->Initialize({
			m_PlatformBackend,
			m_RenderBackend
		});

		if (!initialized)
		{
			m_MainApplication->Shutdown();

			delete m_RenderBackend; m_RenderBackend = nullptr;
			delete m_PlatformBackend; m_PlatformBackend = nullptr;

			return -1;
		}

		if (m_MainWindow)
		{
			m_MainApplication->OpenWindow(m_MainWindow->GetName().ToString(), m_InitialWindowSize, m_MainWindow, m_DefaultWindowConfig);
		}

		m_PlatformBackend->SetContinuousResizeTick([this]
		{
			m_MainApplication->Tick();

			m_RenderBackend->RenderTick();
		});

		m_MainWindow = nullptr;

		m_MainApplication->RefreshStyleRecursively();

		while (!ShouldExit())
		{
			m_PlatformBackend->PumpEvents();

			m_PlatformBackend->Tick();

			m_MainApplication->Tick();

			// Waiting for vsync is what paces this loop, so wait here when nothing was presented.
			if (!m_RenderBackend->RenderTick())
				m_PlatformBackend->WaitForEvents(kIdleWaitMs);
		}

		m_MainApplication->Shutdown();

		delete m_RenderBackend; m_RenderBackend = nullptr;
		delete m_PlatformBackend; m_PlatformBackend = nullptr;

		return returnCode;
	}

	bool FApplication::ShouldExit() const
	{
		if (m_PlatformBackend->IsUserRequestingExit() || m_MainApplication->IsExitRequested())
			return true;

		return m_ExitPolicy == EExitPolicy::OnLastWindowClosed && !m_MainApplication->HasOpenSurfaces();
	}

} // namespace Fusion
