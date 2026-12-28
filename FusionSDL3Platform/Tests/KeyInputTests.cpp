#include <gtest/gtest.h>

#include "Fusion/SDL3Platform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	//! @brief Sends real SDL events through the backend. SDL's dummy driver needs no screen.
	class KeyInputTest : public ::testing::Test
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

		static void Key(EKeyCode key, bool down, bool repeat = false)
		{
			SDL_Event event{};
			event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
			event.key.key = (SDL_Keycode)key;
			event.key.down = down;
			event.key.repeat = repeat;
			SDL_PushEvent(&event);
		}

		//! @brief Each key as one character, in the order reported.
		static std::string Names(const TArray<EKeyCode>& keys)
		{
			std::string names;
			for (EKeyCode key : keys)
				names += (char)key;
			return names;
		}

		std::string KeysDown() { return Names(Backend.GetKeysDownThisTick()); }
		std::string KeysUp() { return Names(Backend.GetKeysUpThisTick()); }
	};

	TEST_F(KeyInputTest, PressAndReleaseInOneFrameReportsBoth)
	{
		Key(EKeyCode::A, true);
		Key(EKeyCode::A, false);
		NextFrame();
		EXPECT_TRUE(Backend.IsKeyDown(EKeyCode::A));
		EXPECT_TRUE(Backend.IsKeyUp(EKeyCode::A));
		EXPECT_FALSE(Backend.IsKeyHeld(EKeyCode::A));
		EXPECT_EQ(KeysDown(), "a");
		EXPECT_EQ(KeysUp(), "a");

		NextFrame();
		EXPECT_FALSE(Backend.IsKeyDown(EKeyCode::A));
		EXPECT_FALSE(Backend.IsKeyUp(EKeyCode::A));
		EXPECT_EQ(KeysDown(), "");
		EXPECT_EQ(KeysUp(), "");
	}

	TEST_F(KeyInputTest, EveryPressInOneFrameIsReportedInOrder)
	{
		for (EKeyCode key : { EKeyCode::B, EKeyCode::A, EKeyCode::B })
		{
			Key(key, true);
			Key(key, false);
		}
		NextFrame();
		EXPECT_EQ(KeysDown(), "bab");
		EXPECT_EQ(KeysUp(), "bab");
	}

	TEST_F(KeyInputTest, PressAndReleaseInSeparateFrames)
	{
		Key(EKeyCode::A, true);
		NextFrame();
		EXPECT_TRUE(Backend.IsKeyDown(EKeyCode::A));
		EXPECT_FALSE(Backend.IsKeyUp(EKeyCode::A));
		EXPECT_TRUE(Backend.IsKeyHeld(EKeyCode::A));

		// A repeat is listed, but isn't a new press.
		Key(EKeyCode::A, true, true);
		NextFrame();
		EXPECT_FALSE(Backend.IsKeyDown(EKeyCode::A));
		EXPECT_TRUE(Backend.IsKeyHeld(EKeyCode::A));
		EXPECT_EQ(KeysDown(), "a");

		Key(EKeyCode::A, false);
		NextFrame();
		EXPECT_FALSE(Backend.IsKeyDown(EKeyCode::A));
		EXPECT_TRUE(Backend.IsKeyUp(EKeyCode::A));
		EXPECT_FALSE(Backend.IsKeyHeld(EKeyCode::A));
	}
}
