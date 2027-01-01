// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Support/Compare.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	class SplitBoxTests : public FWidgetTest
	{
	protected:

		//! @brief Two boxes of 95 with a gap of 10 between them, from 95 to 105.
		void ShowSplitBox(EStackDirection direction, f32 sizeRatio)
		{
			Ref<FSplitBox> splitBox = NewObject<FSplitBox>(nullptr);

			(*splitBox)
				.Direction(direction)
				.Spacing(10)
				.SplitterSizeRatio(sizeRatio)
				.SplitterColor(FColors::Green)
				.SplitterHoverColor(FColors::Blue)
				.ContentHAlign(EHAlign::Fill)
				.ContentVAlign(EVAlign::Fill)
				.HAlign(EHAlign::Fill)
				.VAlign(EVAlign::Fill);

			for (int i = 0; i < 2; i++)
			{
				Ref<FDecoratedBox> box = NewObject<FDecoratedBox>(nullptr);
				box->Background(FColors::Red).FillRatio(1.0f);
				splitBox->AddChild(*box);
			}

			Show(splitBox, { 200, 200 });
		}

		//! @brief Checks the colors just inside and just outside of the gap.
		void ExpectHandleFillsGap(EStackDirection direction, const FColor& color)
		{
			auto at = [&](f32 along) { return direction == EStackDirection::Horizontal ? FVec2(along, 50) : FVec2(50, along); };

			EXPECT_TRUE(SameColor(ColorAt(at(93)), FColors::Red));
			EXPECT_TRUE(SameColor(ColorAt(at(96)), color));
			EXPECT_TRUE(SameColor(ColorAt(at(100)), color));
			EXPECT_TRUE(SameColor(ColorAt(at(104)), color));
			EXPECT_TRUE(SameColor(ColorAt(at(107)), FColors::Red));
		}
	};

	TEST_F(SplitBoxTests, HandleFillsTheGap)
	{
		for (EStackDirection direction : { EStackDirection::Horizontal, EStackDirection::Vertical })
		{
			for (f32 sizeRatio : { 1.0f, 1.5f, 2.0f })
			{
				SCOPED_TRACE(sizeRatio);

				ShowSplitBox(direction, sizeRatio);
				ExpectHandleFillsGap(direction, FColors::Green);

				MoveMouse({ 100, 100 });
				Tick();
				ExpectHandleFillsGap(direction, FColors::Blue);

				MoveMouse({ 20, 20 });
			}
		}
	}

	TEST_F(SplitBoxTests, GrabAreaIsTheSameOnBothSides)
	{
		// The gap is 10 and the area 20, so it reaches 5 past the gap on each side.
		ShowSplitBox(EStackDirection::Horizontal, 2.0f);

		for (f32 inside : { 91.0f, 109.0f })
		{
			MoveMouse({ inside, 50 });
			Tick();
			EXPECT_TRUE(SameColor(ColorAt({ 100, 50 }), FColors::Blue)) << inside;
		}

		for (f32 outside : { 89.0f, 111.0f })
		{
			MoveMouse({ outside, 50 });
			Tick();
			EXPECT_TRUE(SameColor(ColorAt({ 100, 50 }), FColors::Green)) << outside;
		}
	}
}
