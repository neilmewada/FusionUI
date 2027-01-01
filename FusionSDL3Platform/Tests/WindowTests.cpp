#include <gtest/gtest.h>

#include "Fusion/SDL3Platform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	//! @brief Windows need Vulkan, which SDL's offscreen driver has and its dummy driver doesn't.
	class WindowTest : public ::testing::Test, public IFPlatformEventSink
	{
	protected:

		FSDL3PlatformBackend Backend;
		FInstanceHandle Instance;
		FWindowHandle Window;
		int Resizes = 0;
		FWindowHandle Exposed;

		void SetUp() override
		{
			SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_OVERRIDE);
			Instance = Backend.InitializeInstance();
			ASSERT_STREQ(SDL_GetCurrentVideoDriver(), "offscreen");

			Window = Backend.CreateWindow(Instance, "Test", 400, 300, {});
			if (Window.IsNull())
				GTEST_SKIP() << "No Vulkan on this machine";

			Backend.PumpEvents();
			Backend.SetInstanceEventSink(Instance, this);
		}

		void TearDown() override
		{
			Backend.SetInstanceEventSink(Instance, nullptr);
			if (Window.IsValid())
				Backend.DestroyWindow(Window);
			Backend.ShutdownInstance(Instance);
		}

		void OnWindowResized(FWindowHandle, u32, u32) override { Resizes++; }
		void OnWindowExposed(FWindowHandle window) override { Exposed = window; }
	};

	// No PumpEvents(): Windows doesn't return from it while the user drags a window to another monitor.
	TEST_F(WindowTest, ScaleChangeIsReportedImmediately)
	{
		SDL_Event event{};
		event.type = SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED;
		event.window.windowID = Window.Get();
		SDL_PushEvent(&event);

		EXPECT_EQ(Resizes, 1);
	}

	TEST_F(WindowTest, ExposedIsReported)
	{
		SDL_Event event{};
		event.type = SDL_EVENT_WINDOW_EXPOSED;
		event.window.windowID = Window.Get();
		SDL_PushEvent(&event);
		Backend.PumpEvents();

		EXPECT_EQ(Exposed, Window);
	}

	TEST_F(WindowTest, MinimumSizeGrowsASmallerWindow)
	{
		Backend.SetWindowMinimumSize(Window, FVec2i(500, 200));
		Backend.PumpEvents();

		EXPECT_EQ(Backend.GetWindowSize(Window), FVec2i(500, 300));

		Backend.SetWindowSize(Window, FVec2i(100, 100));
		Backend.PumpEvents();

		EXPECT_EQ(Backend.GetWindowSize(Window), FVec2i(500, 200));
	}
}
