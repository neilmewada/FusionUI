#include <gtest/gtest.h>

#include "Fusion/SDL3Platform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	TEST(StartupTest, FailedStartReturnsANullHandle)
	{
		SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no-such-driver", SDL_HINT_OVERRIDE);

		FSDL3PlatformBackend backend;
		EXPECT_TRUE(backend.InitializeInstance().IsNull());
		EXPECT_TRUE(backend.InitializeInstance().IsNull()) << "second try";
	}
}
