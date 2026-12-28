#include "Support/WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	class SpringTest : public FWidgetTest
	{
	protected:

		static constexpr f32 Frame = 1.0f / 60.0f;

		FTestApp App;
		Ref<FButton> Button = NewObject<FButton>(nullptr);

		void SetUp() override
		{
			FWidgetTest::SetUp();
			App.Open(Button);
		}

		//! @brief Ticked by hand, so the frame times are exact.
		Ref<FAnimation> Spring(FVec2 offset)
		{
			return FAnimate_Spring(Button, Transform).Target(FAffineTransform::Translation(offset)).Play();
		}

		f32 X() const { return Button->Transform().tx; }
	};

	TEST_F(SpringTest, LongFrameDoesNotThrowItPastItsTarget)
	{
		Ref<FAnimation> spring = Spring(FVec2(100, 0));

		f32 furthest = 0;
		spring->Tick(0.25f);
		for (int i = 0; i < 300; ++i)
		{
			furthest = std::max(furthest, X());
			spring->Tick(Frame);
		}

		EXPECT_LT(furthest, 110);
		EXPECT_NEAR(X(), 100, 0.01f);
	}

	TEST_F(SpringTest, SettlesAtALowFrameRate)
	{
		Ref<FAnimation> spring = Spring(FVec2(100, 0));

		for (int i = 0; i < 50; ++i)
			spring->Tick(0.1f);

		EXPECT_EQ(spring->GetState(), EAnimationState::Completed);
		EXPECT_NEAR(X(), 100, 0.01f);
	}

	TEST_F(SpringTest, KeepsItsSpeedWhenRedirected)
	{
		Ref<FAnimation> spring = Spring(FVec2(100, 0));
		for (int i = 0; i < 5; ++i)
			spring->Tick(Frame);

		// Sent back the way it came, it should still drift forward for a moment.
		const f32 redirectedAt = X();
		Spring(FVec2(0, 0))->Tick(Frame);
		EXPECT_GT(X(), redirectedAt);
	}

	TEST_F(SpringTest, MovingDoesNotChangeTheScale)
	{
		Ref<FAnimation> spring = Spring(FVec2(100, 0));

		f32 largest = 0;
		for (int i = 0; i < 300; ++i)
		{
			spring->Tick(Frame);
			largest = std::max(largest, std::abs(Button->Transform().m00 - 1));
		}

		EXPECT_LT(largest, 0.0001f);
	}

	TEST_F(SpringTest, GradientStillAnimatesAfterASolidColor)
	{
		auto gradient = [](FColor color)
		{
			FGradient result;
			result.GetStops().Add({ color, 0.0f });
			result.GetStops().Add({ color, 1.0f });
			return FBrush(result);
		};

		Button->Background(gradient(FColors::Red));
		FAnimate_Spring(Button, Background).Target(FColors::Blue).Play()->Tick(Frame);

		Ref<FAnimation> spring = FAnimate_Spring(Button, Background).Target(gradient(FColors::Green)).Play();
		for (int i = 0; i < 300; ++i)
			spring->Tick(Frame);

		ASSERT_EQ(Button->Background().GetBrushStyle(), EBrushStyle::Gradient);
		EXPECT_NEAR(Button->Background().GetGradient().GetStops()[0].Color.r, 0, 0.01f);
	}
}
