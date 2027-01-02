#include "Support/WidgetTest.h"

#include <vector>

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

	TEST_F(FillSpringTest, KeepsItsSpeedWhenASolidColorTurnsIntoAGradient)
	{
		auto redirect = [&](const auto& property, const auto& solid, const auto& end)
		{
			property(solid(FColors::Red));
			TickFrames(SpringTo(solid(FColors::Red)), 300); // stops whatever still moved
			TickFrames(SpringTo(solid(FColors::Blue)), 5);
			return SpringTo(end);
		};
		auto firstColor = [](const auto& fill)
		{
			const auto& stops = fill.GetGradient().GetStops();
			return stops.IsEmpty() ? fill.GetColor() : stops[0].Color;
		};
		auto setBorder = [&](const FPen& pen) { Button->Border(pen); };
		auto setBackground = [&](const FBrush& brush) { Button->Background(brush); };
		auto solidPen = [](FColor color) { return FPen(color, 2); };
		auto solidBrush = [](FColor color) { return FBrush(color); };
		const FGradient allRed = FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Red, 1);

		// Going back to red must look the same, whether the red is a solid color or a gradient.
		auto record = [&](const Ref<FAnimation>& spring, const auto& color)
		{
			std::vector<f32> blues = { color().b };
			for (int i = 0; i < 20; ++i)
			{
				spring->Tick(Frame);
				blues.push_back(color().b);
			}
			return blues;
		};
		auto expectSame = [](const std::vector<f32>& solid, const std::vector<f32>& gradient)
		{
			EXPECT_GT(solid[1], solid[0]); // still drifting towards blue
			for (size_t i = 0; i < solid.size(); ++i)
				EXPECT_NEAR(solid[i], gradient[i], 0.002f) << "frame " << i;
		};

		auto borderColor = [&] { return firstColor(Button->Border()); };
		expectSame(record(redirect(setBorder, solidPen, FPen(FColors::Red, 2)), borderColor),
			record(redirect(setBorder, solidPen, FPen(allRed, 2)), borderColor));

		auto backgroundColor = [&] { return firstColor(Button->Background()); };
		expectSame(record(redirect(setBackground, solidBrush, FBrush(FColors::Red)), backgroundColor),
			record(redirect(setBackground, solidBrush, FBrush(allRed)), backgroundColor));
	}

	TEST_F(FillSpringTest, KeepsItsSpeedWhenTheNumberOfStopsChanges)
	{
		Button->Background(FBrush(FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Red, 1)));
		TickFrames(SpringTo(FBrush(FGradient::Linear().AddStop(FColors::Blue, 0).AddStop(FColors::Blue, 1))), 5);

		const f32 redirectedAt = Button->Background().GetGradient().GetStops()[0].Color.b;
		TickFrames(SpringTo(FBrush(FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Red, 0.3f).AddStop(FColors::Red, 1))), 1);
		EXPECT_GT(Button->Background().GetGradient().GetStops()[0].Color.b, redirectedAt);
	}

	TEST_F(FillSpringTest, CenterAndRadiusGlide)
	{
		auto radial = [](f32 x, f32 radius) { return FGradient::Radial(FVec2(x, 0.5f), radius).AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1); };
		const FGradient start = radial(0.2f, 0.3f);
		const FGradient end = radial(0.8f, 0.9f);

		Button->Background(start);
		Button->Border(FPen(start, 2));
		Ref<FAnimation> background = SpringTo(FBrush(end));
		Ref<FAnimation> border = SpringTo(FPen(end, 2));
		TickFrames(background, 6);
		TickFrames(border, 6);

		for (const FGradient& gradient : { Button->Background().GetGradient(), Button->Border().GetGradient() })
		{
			EXPECT_GT(gradient.GetCenter().x, 0.25f);
			EXPECT_LT(gradient.GetCenter().x, 0.75f);
			EXPECT_GT(gradient.GetRadius(), 0.35f);
			EXPECT_LT(gradient.GetRadius(), 0.85f);
		}

		TickFrames(background, 300);
		TickFrames(border, 300);
		EXPECT_EQ(background->GetState(), EAnimationState::Completed);
		EXPECT_EQ(border->GetState(), EAnimationState::Completed);
		EXPECT_TRUE(Button->Background() == FBrush(end));
	}

	TEST_F(FillSpringTest, StopPositionsGlide)
	{
		auto stopAt = [](f32 position) { return FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, position); };

		Button->Background(stopAt(0.2f));
		TickFrames(SpringTo(FBrush(stopAt(1))), 6);
		EXPECT_GT(Button->Background().GetGradient().GetStops()[1].Position, 0.25f);
		EXPECT_LT(Button->Background().GetGradient().GetStops()[1].Position, 0.95f);
	}

	TEST(GradientLerpTest, BlendsCenterAndRadius)
	{
		const FGradient a = FGradient::Radial(FVec2(0, 0.2f), 0.2f).AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1);
		const FGradient sameStops = FGradient::Radial(FVec2(1, 0.6f), 0.8f).AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1);
		const FGradient moreStops = FGradient::Radial(FVec2(1, 0.6f), 0.8f).AddStop(FColors::Red, 0).AddStop(FColors::Green, 0.5f).AddStop(FColors::Blue, 1);

		for (const FGradient& b : { sameStops, moreStops })
		{
			const FGradient middle = FAnimatable<FGradient>::Lerp(a, b, 0.5f);
			EXPECT_NEAR(middle.GetCenter().x, 0.5f, 0.001f);
			EXPECT_NEAR(middle.GetCenter().y, 0.4f, 0.001f);
			EXPECT_NEAR(middle.GetRadius(), 0.5f, 0.001f);
		}
	}
}
