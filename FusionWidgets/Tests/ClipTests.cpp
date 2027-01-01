#include "Support/Compare.h"
#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	struct FExpectedColor
	{
		FVec2 Point;
		const char* Widget;
	};

	class ClipTest : public FWidgetTest
	{
	protected:

		//! @brief Checks which box is on top at each point, and that layers don't change the picture.
		void CheckClips(const std::function<Ref<TestBox>()>& build, const std::vector<FExpectedColor>& expected = {})
		{
			Ref<TestBox> root = build();
			Show(root);

			Scene scene(root);
			for (const FExpectedColor& e : expected)
				EXPECT_TRUE(SameColor(ColorAt(e.Point), scene.Get<TestBox>(e.Widget).Color)) << "at (" << e.Point.x << ", " << e.Point.y << "), which should show " << e.Widget;

			CheckConsistent(build);
		}
	};

	static Ref<TestBox> Clip(Ref<TestBox> box, f32 radius = 0)
	{
		box->ClipShape(FRoundedRectangle(radius));
		box->ClipContent(true);
		return box;
	}

	static Ref<TestBox> Rotate(Ref<TestBox> box)
	{
		box->Transform(FAffineTransform::Rotation(0.6f));
		return box;
	}

	static Ref<TestBox> Root(std::vector<Ref<TestBox>> children) { return MakeBox("root", 0, 0, 400, 400, children); }

	TEST_F(ClipTest, ChildSpillsPastAClip)
	{
		CheckClips([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("child", 0, -50, 100, 100) })) }); },
			{ { { 150, 75 }, "root" }, { { 150, 125 }, "child" }, { { 150, 175 }, "clip" } });
	}

	TEST_F(ClipTest, OrdinaryWidgetBetweenClipAndChild)
	{
		CheckClips([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("middle", 10, 10, 50, 50, { MakeBox("child", -80, -30, 200, 60) }) })) }); },
			{ { { 60, 100 }, "root" } });
	}

	TEST_F(ClipTest, ChildReachesPastTwoWidgets)
	{
		CheckClips([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("middle", 10, 10, 50, 50, { MakeBox("child", 20, 20, 200, 40) }) })) }); },
			{ { { 250, 150 }, "root" }, { { 150, 150 }, "child" } });
	}

	TEST_F(ClipTest, ClipInsideAClip)
	{
		CheckClips([] { return Root({ Clip(MakeBox("outer", 100, 100, 100, 100, { Clip(MakeBox("inner", 40, -50, 120, 100, { MakeBox("child", -60, 0, 300, 300) })) })) }); },
			{ { { 110, 120 }, "outer" }, { { 170, 120 }, "child" }, { { 170, 80 }, "root" }, { { 230, 120 }, "root" } });
	}

	TEST_F(ClipTest, RoundedClip)
	{
		CheckClips([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("child", 0, 0, 100, 100) }), 50) }); },
			{ { { 104, 104 }, "clip" }, { { 150, 150 }, "child" } });
	}

	TEST_F(ClipTest, RotatedChild)
	{
		CheckClips([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { Rotate(MakeBox("child", 10, 10, 200, 40)) })) }); });
	}

	TEST_F(ClipTest, RotatedClip)
	{
		CheckClips([] { return Root({ Rotate(Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("child", -50, 20, 200, 40) }))) }); });
	}

	TEST_F(ClipTest, WidgetBesideAClipStaysWhole)
	{
		CheckClips([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("child", 0, -50, 100, 100) })), MakeBox("beside", 250, 50, 100, 300) }); },
			{ { { 300, 60 }, "beside" }, { { 300, 340 }, "beside" } });
	}

	TEST_F(ClipTest, ClipHasItsOwnLayer)
	{
		CheckClips([]
		{
			Ref<TestBox> clip = Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("child", 0, -50, 100, 100) }));
			clip->ForcePaintBoundary(true);
			return Root({ clip });
		}, { { { 150, 75 }, "root" } });
	}

	TEST_F(ClipTest, OutlineEscapesTheClip)
	{
		CheckClips([]
		{
			Ref<TestBox> child = MakeBox("child", 0, 0, 100, 100);
			child->Outline = true;
			return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { child })) });
		}, { { { 150, 85 }, "child" }, { { 150, 95 }, "root" } });
	}

	TEST_F(ClipTest, NoClips)
	{
		CheckClips([] { return Root({ MakeBox("outer", 100, 100, 100, 100, { MakeBox("inner", 50, 50, 100, 100) }) }); },
			{ { { 190, 190 }, "inner" } });
	}

	static Ref<TestBox> NestedClips(int levels, bool ownLayers = false)
	{
		static const char* const kNames[] = { "", "clip1", "clip2", "clip3", "clip4", "clip5", "clip6", "clip7", "clip8", "clip9" };

		Ref<TestBox> inner = MakeBox("innermost", -30, -30, 400, 400);
		for (int i = levels; i > 1; i--)
		{
			inner = Clip(MakeBox(kNames[i], -10, -10, 200.0f + i * 10, 200.0f + i * 10, { inner }));
			inner->ForcePaintBoundary(ownLayers);
		}

		// The outermost clip is the tightest, so losing it shows.
		return Root({ Clip(MakeBox(kNames[1], 50, 50, 100, 100, { inner })) });
	}

	TEST_F(ClipTest, EightClipsDeep)
	{
		CheckClips([] { return NestedClips(8); }, { { { 100, 105 }, "innermost" }, { { 160, 105 }, "root" } });
	}

	TEST_F(ClipTest, NineClipsDeepOnlyWarns)
	{
		Show(NestedClips(9, true));
		Tick(5);

		// Kept between repeats of this test, because the library only warns once per run.
		static int warnings = 0;
		warnings += FTestApp::WarningCount();
		EXPECT_EQ(warnings, 1);
	}

	class ChangingClipTest : public ClipTest
	{
	protected:

		Ref<TestBox> child = MakeBox("child", 0, -50, 100, 200);
		Ref<TestBox> clip = Clip(MakeBox("clip", 100, 100, 100, 100, { child }));
		Ref<TestBox> root = Root({ clip });

		void SetUp() override
		{
			ClipTest::SetUp();
			child->ForcePaintBoundary(true);
			Show(root);
		}
	};

	TEST_F(ClipTest, CircleIsRoundAndCentered)
	{
		for (FVec2 size : { FVec2(200, 100), FVec2(100, 200) })
		{
			Ref<TestBox> child = MakeBox("child", 0, 0, size.x, size.y);
			Ref<TestBox> clip = Clip(MakeBox("clip", 100, 100, size.x, size.y, { child }));
			clip->ClipShape(FCircle());
			Show(Root({ clip }));

			// The radius is 50, so these are 45 and 57 away from the center.
			const FVec2 center = FVec2(100, 100) + size * 0.5f;
			for (FVec2 inside : { FVec2(0, 0), FVec2(-45, 0), FVec2(45, 0), FVec2(0, -45), FVec2(0, 45) })
				EXPECT_TRUE(SameColor(ColorAt(center + inside), child->Color)) << "at (" << inside.x << ", " << inside.y << ") from the center";
			for (FVec2 outside : { FVec2(-40, -40), FVec2(40, -40), FVec2(-40, 40), FVec2(40, 40) })
				EXPECT_TRUE(SameColor(ColorAt(center + outside), clip->Color)) << "at (" << outside.x << ", " << outside.y << ") from the center";
		}
	}

	TEST_F(ChangingClipTest, NewShapeAppliesWithoutRepaintingTheChild)
	{
		const int paints = child->PaintCount;

		clip->ClipShape(FRoundedRectangle(50));
		clip->MarkPaintDirty();
		Tick();

		EXPECT_TRUE(SameColor(ColorAt({ 104, 104 }), clip->Color));
		EXPECT_TRUE(SameColor(ColorAt({ 150, 150 }), child->Color));
		EXPECT_EQ(child->PaintCount, paints);
	}

	TEST_F(ChangingClipTest, ClipTurnedOff)
	{
		clip->ClipContent(false);
		clip->MarkPaintDirty();
		Tick();

		EXPECT_TRUE(SameColor(ColorAt({ 150, 75 }), child->Color));
	}

	static FChange SetClip(bool on)
	{
		return [on](Scene& s)
		{
			s.Get<TestBox>("clip").ClipContent(on);
			s["clip"].MarkPaintDirty();
		};
	}

	TEST_F(ChangingClipTest, TurningAClipOffAndOnIsConsistent)
	{
		CheckConsistent([] { return Root({ Clip(MakeBox("clip", 100, 100, 100, 100, { MakeBox("child", 0, -50, 100, 200) })) }); },
			{ SetClip(false), SetClip(true) });
	}

	TEST_F(ChangingClipTest, ClipsDoNotPileUpOverFrames)
	{
		Scene scene(root);
		SetClip(false)(scene);
		Tick();
		SetClip(true)(scene);
		Tick();
		const SizeT clips = LastFrame()->clipRectArray.Size();

		Tick(3);

		EXPECT_EQ(LastFrame()->clipRectArray.Size(), clips);
		EXPECT_TRUE(SameColor(ColorAt({ 150, 75 }), root->Color));
	}

	//! @brief Shows a label in a 100 x 100 box, moved by `offset`, and returns the right edge of the last letter.
	class ClippedTextTest : public FWidgetTest
	{
	protected:

		f32 RightEdgeOfText(FVec2 offset, bool clipped)
		{
			Ref<FLabel> label = NewObject<FLabel>(nullptr);
			label->Text("one two three");
			label->Transform(FAffineTransform::Translation(offset));

			Ref<FDecoratedBox> box = NewObject<FDecoratedBox>(nullptr);
			box->Width(100);
			box->Height(100);
			box->ClipContent(clipped);
			box->Child(*label);

			Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
			stack->ContentHAlign(EHAlign::Left);
			stack->AddChildWidget(box);
			Show(stack);

			f32 right = -1e9f;
			const IPtr<FRenderSnapshot> frame = LastFrame();
			for (SizeT i = 0; i < frame->vertexArray.Size(); i++)
				right = std::max(right, frame->vertexArray[i].pos.x);
			return right;
		}
	};

	TEST_F(ClippedTextTest, LettersStayInPlaceWhenEarlierOnesAreCutOff)
	{
		EXPECT_FLOAT_EQ(RightEdgeOfText({ -40, 0 }, true), RightEdgeOfText({ -40, 0 }, false));
	}

	// Spaces have no height, so on a line cut in half they are outside the clip while the letters aren't.
	TEST_F(ClippedTextTest, SpacesKeepTheirWidthOnALineCutInHalf)
	{
		EXPECT_FLOAT_EQ(RightEdgeOfText({ 0, 92 }, true), RightEdgeOfText({ 0, 92 }, false));
	}
}
