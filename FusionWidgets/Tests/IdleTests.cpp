#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	//! @brief A frame is only sent when something in the window looks different.
	class IdleTest : public FWidgetTest
	{
	protected:

		Ref<FDecoratedBox> box = NewObject<FDecoratedBox>(nullptr);
		Ref<FDecoratedBox> child = NewObject<FDecoratedBox>(nullptr);

		void SetUp() override
		{
			FWidgetTest::SetUp();
			child->MinWidth(50);
			child->MinHeight(50);
			child->Background(FColors::Red);
			box->Child(*child);
			Show(box);
			Tick(3); // opening a window can take a few frames to settle
		}

		Ref<FOverlaySurface> OpenOverlay()
		{
			Ref<FOverlaySurface> overlay = NewObject<FOverlaySurface>(nullptr);
			EXPECT_TRUE(GetSurface()->AddChildSurface(overlay));
			Ref<FDecoratedBox> content = NewObject<FDecoratedBox>(nullptr);
			content->Background(FColors::Blue);
			overlay->SetOwningWidget(content);
			overlay->SetSize(FVec2(100, 100));
			return overlay;
		}
	};

	TEST_F(IdleTest, NothingChanged)
	{
		EXPECT_EQ(FramesIn(10), 0);
	}

	TEST_F(IdleTest, RepaintIsOneFrame)
	{
		child->MarkPaintDirty();
		EXPECT_EQ(FramesIn(10), 1);
	}

	TEST_F(IdleTest, PropertyChangeIsOneFrame)
	{
		child->Background(FColors::Green);
		EXPECT_EQ(FramesIn(10), 1);
		EXPECT_TRUE(SameColor(ColorAt(CenterOf(*child)), FColors::Green));

		child->MinWidth(80);
		EXPECT_EQ(FramesIn(10), 1);

		child->Visible(false);
		EXPECT_EQ(FramesIn(10), 1);
	}

	// A widget with its own layer repaints without its parent.
	TEST_F(IdleTest, RepaintInAnotherLayer)
	{
		child->Opacity(0.5f);
		EXPECT_GT(FramesIn(10), 0);

		child->MarkPaintDirty();
		EXPECT_EQ(FramesIn(10), 1);
	}

	TEST_F(IdleTest, AddingAndRemovingAWidget)
	{
		box->Child(*NewObject<FDecoratedBox>(nullptr));
		EXPECT_GT(FramesIn(10), 0);
		EXPECT_EQ(FramesIn(10), 0);
	}

	TEST_F(IdleTest, OverlayOpensMovesRepaintsAndCloses)
	{
		Ref<FOverlaySurface> overlay = OpenOverlay();
		EXPECT_GT(FramesIn(10), 0);
		EXPECT_EQ(FramesIn(10), 0);

		overlay->SetPositionInParent(FVec2(200, 200));
		EXPECT_EQ(FramesIn(10), 1);
		EXPECT_TRUE(SameColor(ColorAt(FVec2(250, 250)), FColors::Blue));

		// The position it already has.
		overlay->SetPositionInParent(FVec2(200, 200));
		EXPECT_EQ(FramesIn(10), 0);

		overlay->GetRootWidget()->MarkPaintDirty();
		EXPECT_EQ(FramesIn(10), 1);

		overlay->Close();
		EXPECT_GT(FramesIn(10), 0);
		EXPECT_EQ(FramesIn(10), 0);
	}

	TEST_F(IdleTest, OverlayInAnOverlay)
	{
		Ref<FOverlaySurface> outer = OpenOverlay();
		Ref<FOverlaySurface> inner = NewObject<FOverlaySurface>(nullptr);
		ASSERT_TRUE(outer->AddChildSurface(inner));
		Tick(3);
		ASSERT_EQ(FramesIn(10), 0);

		inner->SetPositionInParent(FVec2(20, 20));
		EXPECT_EQ(FramesIn(10), 1);
	}

	TEST_F(IdleTest, WindowChanges)
	{
		ResizeWindow({ 700, 500 });
		EXPECT_EQ(FramesIn(10), 1);

		// Same size in UI units, but more pixels.
		ChangeScale(2.0f, { 700, 500 });
		EXPECT_EQ(FramesIn(10), 1);
		EXPECT_FLOAT_EQ(LastFrame()->viewData.PixelResolution.x, 1400);
	}

	TEST_F(IdleTest, OnlyTheWindowThatChanged)
	{
		Ref<FDecoratedBox> content = NewObject<FDecoratedBox>(nullptr);
		ASSERT_TRUE(GetSurface()->OpenChildWindow("Other", { 300, 200 }, content));
		Tick(3);
		ASSERT_EQ(FramesIn(10), 0);

		content->MarkPaintDirty();
		EXPECT_EQ(FramesIn(10), 1);
		child->MarkPaintDirty();
		EXPECT_EQ(FramesIn(10), 1);
	}

	TEST_F(IdleTest, AnimationIsAFrameEveryTickUntilItEnds)
	{
		FAnimate_Tween(child, Background).Duration(1000.0f).From(FBrush(FColors::Red)).To(FBrush(FColors::Blue)).Play();

		EXPECT_GE(FramesIn(10), 9); // it may start on the next tick
	}
}
