#include "Support/WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	class FBrokenPlatform : public FFakePlatform
	{
	public:

		FInstanceHandle InitializeInstance() override { return FInstanceHandle::NullValue; }
	};

	TEST_F(FWidgetTest, RunReturnsAnErrorIfThePlatformCantStart)
	{
		ExpectErrors();

		// Run() deletes both.
		FBrokenPlatform* platform = new FBrokenPlatform();
		FFakeRenderer* renderer = new FFakeRenderer(platform);

		FApplication app(0, nullptr);
		app.SetPlatformBackend(platform);
		app.SetRenderBackend(renderer);
		app.CreateMainWindow<FLabel>();

		EXPECT_EQ(app.Run(), -1);
		EXPECT_GT(FTestApp::ErrorCount(), 0);
	}
}
