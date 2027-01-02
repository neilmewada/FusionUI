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

	TEST_F(SpringTest, PenGradientReachesItsTarget)
	{
		auto pen = [](FColor start, FColor end, f32 angle)
		{
			return FPen::Gradient(FGradient::Linear(angle).AddStop(start, 0).AddStop(end, 1), 2);
		};
		auto startColor = [&] { return Button->Border().GetGradient().GetStops()[0].Color; };

		Button->Border(pen(FColors::Red, FColors::White, 0));
		const FPen target = pen(FColors::Blue, FColors::Black, 1);
		Ref<FAnimation> spring = FAnimate_Spring(Button, Border).Target(target).Play();

		for (int i = 0; i < 5; ++i)
			spring->Tick(Frame);
		EXPECT_GT(startColor().r, 0.1f);
		EXPECT_LT(startColor().r, 0.9f);

		for (int i = 0; i < 300; ++i)
			spring->Tick(Frame);

		EXPECT_EQ(spring->GetState(), EAnimationState::Completed);
		EXPECT_NEAR(startColor().r, 0, 0.01f);
		EXPECT_NEAR(startColor().b, 1, 0.01f);
		EXPECT_NEAR(Button->Border().GetGradient().GetStops()[1].Color.r, 0, 0.01f);
		EXPECT_NEAR(Button->Border().GetGradient().GetStops()[1].Position, 1, 0.01f);
		EXPECT_NEAR(Button->Border().GetGradient().GetAngle(), 1, 0.01f);
	}

	class FillSpringTest : public SpringTest
	{
	protected:

		const FGradient TwoStops = FGradient::Linear(1).AddStop(FColors::Blue, 0).AddStop(FColors::Green, 1);
		const FGradient ThreeStops = FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::White, 0.3f).AddStop(FColors::Blue, 1);

		Ref<FAnimation> SpringTo(const FPen& target) { return FAnimate_Spring(Button, Border).Target(target).Play(); }
		Ref<FAnimation> SpringTo(const FBrush& target) { return FAnimate_Spring(Button, Background).Target(target).Play(); }

		static void TickFrames(const Ref<FAnimation>& spring, int count)
		{
			for (int i = 0; i < count; ++i)
				spring->Tick(Frame);
		}

		void ExpectReaches(const FPen& from, const FPen& to)
		{
			Button->Border(from);
			Ref<FAnimation> spring = SpringTo(to);
			TickFrames(spring, 300);
			EXPECT_EQ(spring->GetState(), EAnimationState::Completed);
			EXPECT_TRUE(Button->Border() == to);
		}

		void ExpectReaches(const FBrush& from, const FBrush& to)
		{
			Button->Background(from);
			Ref<FAnimation> spring = SpringTo(to);
			TickFrames(spring, 300);
			EXPECT_EQ(spring->GetState(), EAnimationState::Completed);
			EXPECT_TRUE(Button->Background() == to);
		}
	};

	TEST_F(FillSpringTest, PenGoesBetweenSolidAndGradient)
	{
		ExpectReaches(FPen(FColors::Red, 2), FPen(TwoStops, 4));
		ExpectReaches(FPen(TwoStops, 4), FPen(FColors::Red, 2));
	}

	TEST_F(FillSpringTest, BrushGoesBetweenSolidAndGradient)
	{
		ExpectReaches(FBrush(FColors::Red), FBrush(TwoStops));
		ExpectReaches(FBrush(TwoStops), FBrush(FColors::Red));
	}

	TEST_F(FillSpringTest, GoesBetweenNothingAndGradient)
	{
		ExpectReaches(FPen(), FPen(TwoStops, 4));
		ExpectReaches(FPen(TwoStops, 4), FPen());
		ExpectReaches(FBrush(), FBrush(TwoStops));
		ExpectReaches(FBrush(TwoStops), FBrush());
	}

	TEST_F(FillSpringTest, GoesBetweenGradientsWithDifferentStops)
	{
		ExpectReaches(FPen(TwoStops, 2), FPen(ThreeStops, 2));
		ExpectReaches(FBrush(ThreeStops), FBrush(TwoStops));
	}

	TEST_F(FillSpringTest, GoesBetweenImageAndGradient)
	{
		ExpectReaches(FBrush(FName("Image")), FBrush(TwoStops));
		ExpectReaches(FBrush(TwoStops), FBrush(FName("Image")));
	}

	TEST_F(FillSpringTest, SolidTurnsIntoAGradientWithoutAJump)
	{
		Button->Border(FPen(FColors::Red, 2));
		Button->Background(FColors::Red);
		Ref<FAnimation> border = SpringTo(FPen(TwoStops, 2));
		Ref<FAnimation> background = SpringTo(FBrush(TwoStops));

		auto stopColors = [&](const FGradient& gradient, const FColor& tint)
		{
			EXPECT_EQ(gradient.GetStops().Size(), 2);
			EXPECT_NEAR(tint.r, 1, 0.01f);
			EXPECT_NEAR(tint.a, 1, 0.01f);
			return gradient.GetStops()[0].Color;
		};
		auto check = [&](f32 smallestRed, f32 largestRed)
		{
			for (FColor color : { stopColors(Button->Border().GetGradient(), Button->Border().GetColor()),
				stopColors(Button->Background().GetGradient(), Button->Background().GetColor()) })
			{
				EXPECT_GT(color.r, smallestRed);
				EXPECT_LT(color.r, largestRed);
				EXPECT_NEAR(color.a, 1, 0.01f);
			}
		};

		TickFrames(border, 1);
		TickFrames(background, 1);
		check(0.9f, 1.0f);

		TickFrames(border, 6);
		TickFrames(background, 6);
		check(0.1f, 0.9f);
	}

	TEST_F(FillSpringTest, CanBeRedirectedBetweenKinds)
	{
		Button->Border(FPen(FColors::Red, 2));
		Button->Background(FColors::Red);

		for (const FGradient& gradient : { ThreeStops, TwoStops })
		{
			TickFrames(SpringTo(FPen(FColors::Blue, 2)), 5);
			TickFrames(SpringTo(FPen(gradient, 2)), 5);
			TickFrames(SpringTo(FBrush(FColors::Blue)), 5);
			TickFrames(SpringTo(FBrush(gradient)), 5);
		}

		Ref<FAnimation> border = SpringTo(FPen(ThreeStops, 2));
		Ref<FAnimation> background = SpringTo(FBrush(ThreeStops));
		TickFrames(border, 300);
		TickFrames(background, 300);

		EXPECT_EQ(border->GetState(), EAnimationState::Completed);
		EXPECT_EQ(background->GetState(), EAnimationState::Completed);
		EXPECT_TRUE(Button->Border() == FPen(ThreeStops, 2));
		EXPECT_TRUE(Button->Background() == FBrush(ThreeStops));
	}
}
