#include <gtest/gtest.h>

#include "Fusion/SDL3Platform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	//! @brief Sends real SDL events through the backend. SDL's dummy driver needs no screen.
	class MouseInputTest : public ::testing::Test
	{
	protected:

		FSDL3PlatformBackend Backend;
		FInstanceHandle Instance;

		void SetUp() override
		{
			SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
			Instance = Backend.InitializeInstance();
			ASSERT_STREQ(SDL_GetCurrentVideoDriver(), "dummy");
			NextFrame();
		}

		void TearDown() override { Backend.ShutdownInstance(Instance); }

		void NextFrame()
		{
			Backend.PumpEvents();
			Backend.Tick();
		}

		static void Button(EMouseButton button, bool down, int clicks = 1)
		{
			SDL_Event event{};
			event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
			event.button.button = (Uint8)button;
			event.button.down = down;
			event.button.clicks = (Uint8)clicks;
			SDL_PushEvent(&event);
		}

		static void Wheel(f32 x, f32 y, SDL_MouseWheelDirection direction = SDL_MOUSEWHEEL_NORMAL)
		{
			SDL_Event event{};
			event.type = SDL_EVENT_MOUSE_WHEEL;
			event.wheel.x = x;
			event.wheel.y = y;
			event.wheel.direction = direction;
			SDL_PushEvent(&event);
		}
	};

	TEST_F(MouseInputTest, PressAndReleaseInOneFrameReportsBoth)
	{
		for (EMouseButton button : { EMouseButton::Left, EMouseButton::Right })
		{
			Button(button, true, 2);
			Button(button, false, 2);
			NextFrame();
			EXPECT_TRUE(Backend.IsMouseButtonDown(button));
			EXPECT_TRUE(Backend.IsMouseButtonUp(button));
			EXPECT_FALSE(Backend.IsMouseButtonHeld(button));
			EXPECT_EQ(Backend.GetMouseButtonClicks(button), 2);

			NextFrame();
			EXPECT_FALSE(Backend.IsMouseButtonDown(button));
			EXPECT_FALSE(Backend.IsMouseButtonUp(button));
			EXPECT_EQ(Backend.GetMouseButtonClicks(button), 0);
		}
	}

	// Uses the right button, because the backend releases the left one when the real mouse isn't holding it.
	TEST_F(MouseInputTest, PressAndReleaseInSeparateFrames)
	{
		constexpr EMouseButton button = EMouseButton::Right;

		Button(button, true);
		NextFrame();
		EXPECT_TRUE(Backend.IsMouseButtonDown(button));
		EXPECT_FALSE(Backend.IsMouseButtonUp(button));
		EXPECT_TRUE(Backend.IsMouseButtonHeld(button));
		EXPECT_EQ(Backend.GetMouseButtonClicks(button), 1);

		NextFrame();
		EXPECT_FALSE(Backend.IsMouseButtonDown(button));
		EXPECT_TRUE(Backend.IsMouseButtonHeld(button));
		EXPECT_EQ(Backend.GetMouseButtonClicks(button), 1);

		Button(button, false);
		NextFrame();
		EXPECT_FALSE(Backend.IsMouseButtonDown(button));
		EXPECT_TRUE(Backend.IsMouseButtonUp(button));
		EXPECT_FALSE(Backend.IsMouseButtonHeld(button));
	}

	// SDL's values already follow the setting, so flipping them again would scroll the wrong way.
	TEST_F(MouseInputTest, NaturalScrollingIsNotAppliedTwice)
	{
		for (SDL_MouseWheelDirection direction : { SDL_MOUSEWHEEL_NORMAL, SDL_MOUSEWHEEL_FLIPPED })
		{
			Wheel(1, 2, direction);
			NextFrame();
			EXPECT_EQ(Backend.GetMouseWheelDelta(), FVec2(-1, 2));
		}
	}

	TEST_F(MouseInputTest, WheelEventsInOneFrameAddUp)
	{
		Wheel(0, 1);
		NextFrame();
		const FVec2 vertical = Backend.GetMouseWheelDelta();

		Wheel(1, 0);
		NextFrame();
		const FVec2 horizontal = Backend.GetMouseWheelDelta();

		Wheel(0, 1);
		Wheel(1, 0);
		Wheel(0, 2);
		NextFrame();
		EXPECT_EQ(Backend.GetMouseWheelDelta(), vertical * 3 + horizontal);

		NextFrame();
		EXPECT_EQ(Backend.GetMouseWheelDelta(), FVec2());
	}
}
