#include "Support/FrameReader.h"
#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	static Ref<FLabel> MakeLabel(const char* text)
	{
		Ref<FLabel> label = NewObject<FLabel>(nullptr);
		label->Text(text);
		return label;
	}

	static FVec2 ShownTextSize(const char* text)
	{
		FTestApp app;
		Ref<FLabel> label = MakeLabel(text);
		Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
		stack->AddChildWidget(label);
		app.Open(stack);
		app.Tick();
		return label->GetDesiredSize();
	}

	TEST(FTestAppTest, TextHasASizeWithoutAGpu)
	{
		const FVec2 one = ShownTextSize("Hello"), two = ShownTextSize("Hello Hello");
		EXPECT_GT(one.x, 0);
		EXPECT_GT(one.y, 0);
		EXPECT_GT(two.x, one.x);
	}

	TEST_F(FWidgetTest, SubmitsAFrame)
	{
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600))));

		ASSERT_TRUE(LastFrame());
		EXPECT_GT(LastFrame()->renderPassArray.Size(), 0);
	}

	TEST_F(FWidgetTest, ScaleDoesNotMoveClicks)
	{
		Ref<TestBox> card = MakeBox("card", FRect(FVec2(10, 10), FVec2(60, 60)));
		int clicks = 0;
		card->OnPress = [&] { clicks++; };
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { card }), { 800, 600 }, 2.0f);

		EXPECT_EQ(WidgetAt({ 45, 45 }), card.Get());
		EXPECT_NE(WidgetAt({ 90, 90 }), card.Get());
		Click({ 45, 45 });
		EXPECT_EQ(clicks, 1);
	}

	TEST_F(FWidgetTest, ResizeChangesTheLayout)
	{
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600))));
		EXPECT_EQ(GetSurface()->GetAvailableSize(), FVec2(800, 600));

		ResizeWindow({ 400, 300 });
		Tick();

		EXPECT_EQ(GetSurface()->GetAvailableSize(), FVec2(400, 300));
	}

	// The window keeps its 800x600 pixels.
	TEST_F(FWidgetTest, ScaleChangeUpdatesTheLayout)
	{
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600))));

		ChangeScale(2.0f, { 400, 300 });
		Tick();

		EXPECT_EQ(GetSurface()->GetDpiScale(), 2.0f);
		EXPECT_EQ(GetSurface()->GetAvailableSize(), FVec2(400, 300));
		EXPECT_EQ(GetSurface()->GetPixelSize(), FVec2(800, 600));
	}

	// The OS usually grows the window by the same factor, so its size in UI units stays the same.
	TEST_F(FWidgetTest, ScaleChangeUpdatesThePixelSizeIfTheLayoutStaysTheSame)
	{
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600))));

		ChangeScale(2.0f, { 800, 600 });
		Tick();

		EXPECT_EQ(GetSurface()->GetAvailableSize(), FVec2(800, 600));
		EXPECT_EQ(LastFrame()->viewData.PixelResolution, FVec2(1600, 1200));
	}

	// Painting uses the scale, for example for the size of images.
	TEST_F(FWidgetTest, ScaleChangeRepaintsEveryLayer)
	{
		Ref<TestBox> inner = MakeBox("inner", FRect(FVec2(0, 0), FVec2(50, 50)));
		inner->ForcePaintBoundary(true);
		Ref<TestBox> outer = MakeBox("outer", FRect(FVec2(0, 0), FVec2(100, 100)), { inner });
		outer->ForcePaintBoundary(true);
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { outer }));
		Tick();
		inner->PaintCount = outer->PaintCount = 0;

		ChangeScale(2.0f, { 800, 600 });
		Tick();

		EXPECT_EQ(outer->PaintCount, 1);
		EXPECT_EQ(inner->PaintCount, 1);
	}

	TEST_F(FWidgetTest, ScaleChangeReachesNestedOverlays)
	{
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600))));

		Ref<TestBox> content = MakeBox("content", FRect(FVec2(0, 0), FVec2(100, 50)));
		Ref<FOverlaySurface> outer = NewObject<FOverlaySurface>(nullptr);
		Ref<FOverlaySurface> inner = NewObject<FOverlaySurface>(nullptr);
		ASSERT_TRUE(GetSurface()->AddChildSurface(outer));
		ASSERT_TRUE(outer->AddChildSurface(inner));
		inner->SetOwningWidget(content);
		inner->SetSize(FVec2(100, 50));
		Tick(2);
		content->PaintCount = 0;

		ChangeScale(2.0f, { 800, 600 });
		Tick();

		EXPECT_EQ(inner->GetDpiScale(), 2.0f);
		EXPECT_EQ(inner->GetAvailableSize(), FVec2(100, 50));
		EXPECT_EQ(inner->GetPixelSize(), FVec2(200, 100));
		EXPECT_EQ(content->PaintCount, 1);
	}

	// These two run in order: the first leaves the mouse held down.
	TEST_F(FWidgetTest, MouseHeldAtTheEnd)
	{
		Ref<TestBox> root = MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)));
		int presses = 0;
		root->OnPress = [&] { presses++; };
		Show(root);

		MoveMouse({ 50, 50 });
		HoldMouse();

		EXPECT_EQ(presses, 1);
	}

	TEST_F(FWidgetTest, NextTestStartsClean)
	{
		Ref<TestBox> root = MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)));
		int presses = 0;
		root->OnPress = [&] { presses++; };
		Show(root);
		EXPECT_EQ(presses, 0);

		Click({ 50, 50 });

		EXPECT_EQ(presses, 1);
	}

	TEST_F(FWidgetTest, ThrowingWidgetIsReported)
	{
		Ref<TestBox> box = MakeBox("box", FRect(FVec2(0, 0), FVec2(100, 100)));
		box->OnPress = [] { throw FException("thrown on purpose"); };
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { box }));
		ExpectErrors();

		Click({ 50, 50 });

		EXPECT_EQ(FTestApp::ErrorCount(), 1);
		EXPECT_NE(WidgetAt({ 50, 50 }), box.Get());
	}

	TEST(FTestAppTest, TwentyAppsOpenAndClose)
	{
		FTestApp::ResetErrors();
		for (int i = 0; i < 20; i++)
		{
			FTestApp app;
			app.Open(MakeLabel("Hello"));
			app.Tick(2);
			ASSERT_TRUE(app.Renderer.LastFrame(app.Window));
		}
		EXPECT_EQ(FTestApp::ErrorCount(), 0);
	}

	// - Reading the frame -

	TEST_F(FWidgetTest, ColorAtReadsTheTopWidget)
	{
		Ref<TestBox> card = MakeBox("card", FRect(FVec2(10, 10), FVec2(60, 60)));
		Ref<TestBox> panel = MakeBox("panel", FRect(FVec2(20, 20), FVec2(120, 120)), { card });
		Ref<TestBox> root = MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { panel });
		Show(root);

		EXPECT_TRUE(SameColor(ColorAt({ 50, 45 }), card->Color));
		EXPECT_TRUE(SameColor(ColorAt({ 100, 105 }), panel->Color));
		EXPECT_TRUE(SameColor(ColorAt({ 300, 205 }), root->Color));
	}

	TEST_F(FWidgetTest, ColorAtBlendsTransparency)
	{
		Ref<TestBox> glass = MakeBox("glass", FRect(FVec2(0, 0), FVec2(100, 100)));
		Ref<TestBox> root = MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { glass });
		glass->Color = FColor(1, 1, 1, 0.5f);
		root->Color = FColor(0, 0, 0, 1);
		Show(root);

		const FColor color = ColorAt({ 50, 45 });

		EXPECT_NEAR(color.r, 0.5f, 1 / 255.0f);
		EXPECT_NEAR(color.g, 0.5f, 1 / 255.0f);
		EXPECT_NEAR(color.b, 0.5f, 1 / 255.0f);
		EXPECT_NEAR(color.a, 1.0f, 1 / 255.0f);
	}

	TEST_F(FWidgetTest, ColorAtFollowsClips)
	{
		Ref<TestBox> child = MakeBox("child", FRect(FVec2(50, 50), FVec2(250, 150)));
		Ref<TestBox> clip = MakeBox("clip", FRect(FVec2(100, 100), FVec2(200, 200)), { child });
		Ref<TestBox> root = MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { clip });
		clip->ClipContent(true);
		Show(root);

		EXPECT_TRUE(SameColor(ColorAt({ 180, 175 }), child->Color));
		EXPECT_TRUE(SameColor(ColorAt({ 250, 175 }), root->Color));
	}

	TEST_F(FWidgetTest, ColorAtFollowsRoundedClips)
	{
		Ref<TestBox> child = MakeBox("child", FRect(FVec2(0, 0), FVec2(100, 100)));
		Ref<TestBox> clip = MakeBox("clip", FRect(FVec2(0, 0), FVec2(100, 100)), { child });
		clip->ClipShape(FRoundedRectangle(50));
		clip->ClipContent(true);
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { clip }));

		EXPECT_TRUE(SameColor(ColorAt({ 4, 4 }), clip->Color));
		EXPECT_TRUE(SameColor(ColorAt({ 50, 50 }), child->Color));
	}

	TEST_F(FWidgetTest, ColorAtRefusesText)
	{
		Ref<FLabel> label = MakeLabel("MMMMMMMM");
		Ref<FDecoratedBox> box = NewObject<FDecoratedBox>(nullptr);
		box->Background(FColor(0, 0, 0));
		box->Child(*label);
		Show(box);
		FFrameReader reader(LastFrame());

		bool refused = false;
		for (float x = 0.5f; x < 800 && !refused; x += 1)
		{
			std::string whyNot;
			refused = !reader.ColorAt({ x, 10 }, whyNot) && whyNot.find("SDFText") != std::string::npos;
		}
		EXPECT_TRUE(refused);
	}

	TEST_F(FWidgetTest, DiagonalCountsOnce)
	{
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(500, 500))));
		FFrameReader reader(LastFrame());

		for (float i = 0.3f; i < 500; i += 0.7f)
		{
			EXPECT_EQ(reader.CoversAt({ i, i }).size(), 1) << i;
			EXPECT_EQ(reader.CoversAt({ i, 500 - i }).size(), 1) << i;
		}
	}
}
