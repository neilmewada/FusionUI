#include "Support/Compare.h"
#include "Support/Internals.h"
#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	TEST_F(FWidgetTest, CardIsClickableAfterSlidingOut)
	{
		Ref<TestBox> card = MakeBox("card", FRect(FVec2(10, 10), FVec2(60, 60)));
		Ref<TestBox> panel = MakeBox("panel", FRect(FVec2(20, 20), FVec2(120, 120)), { card });
		card->ForcePaintBoundary(true);
		int clicks = 0;
		card->OnPress = [&] { clicks++; };
		Show(MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), { panel }));

		card->Transform(FAffineTransform::Translation(FVec2(220, 0)));
		Tick();
		Click(CenterOf(*card));

		EXPECT_EQ(clicks, 1);
	}

	TEST_F(FWidgetTest, PressAndReleaseInOneFrameClicksAButton)
	{
		FTestApp app;
		Ref<FButton> button = NewObject<FButton>(nullptr);
		int clicks = 0;
		button->OnClick([&] { clicks++; });
		app.Open(button);
		app.Platform.MousePosition = FVec2(400, 300);
		app.Tick(2);

		app.Platform.Press(EMouseButton::Left);
		app.Platform.Release(EMouseButton::Left);
		app.Tick(2);

		EXPECT_EQ(clicks, 1);
		EXPECT_FALSE(button->TestStyleState(EStyleState::Pressed));
	}

	struct FExpectedHit
	{
		FVec2 Point;
		const char* Widget;
	};

	//! @brief root > stack > panel > card > badge, where the card has its own layer and can move out of the panel.
	class MovingCardTest : public FWidgetTest
	{
	protected:

		using FSetup = std::function<void(Scene&)>;

		static Ref<FWidget> Build(const FSetup& setup)
		{
			Ref<TestBox> card = MakeBox("card", 10, 10, 50, 50, { MakeBox("badge", 10, 10, 20, 20) });
			card->ForcePaintBoundary(true);
			Ref<FWidget> root = MakeBox("root", 0, 0, 400, 400, { MakeBox("stack", 10, 10, 200, 200, { MakeBox("panel", 20, 20, 100, 100, { card }) }) });

			Scene scene(root);
			if (setup)
				setup(scene);
			return root;
		}

		void CheckHits(const std::vector<FChange>& changes, const std::vector<FExpectedHit>& expected, const FSetup& setup = {})
		{
			Ref<FWidget> root = Build(setup);
			Show(root);

			Scene scene(root);
			auto parentPaints = [&]
			{
				return scene.Get<TestBox>("panel").PaintCount + scene.Get<TestBox>("stack").PaintCount + scene.Get<TestBox>("root").PaintCount;
			};
			const int paints = parentPaints();

			for (const FChange& change : changes)
			{
				change(scene);
				Tick();
			}

			EXPECT_EQ(parentPaints(), paints) << "moving the card repainted its parents";
			for (const FExpectedHit& e : expected)
			{
				FWidget* hit = WidgetAt(e.Point);
				EXPECT_EQ(hit, &scene[e.Widget]) << "at (" << e.Point.x << ", " << e.Point.y << "): expected " << e.Widget
					<< ", got " << (hit ? hit->GetName().ToString().CStr() : "nothing");
			}
		}

		void CheckHitsAndCompare(const std::vector<FChange>& changes, const std::vector<FExpectedHit>& expected, const FSetup& setup = {})
		{
			CheckHits(changes, expected, setup);
			CheckConsistent([=] { return Build(setup); }, changes);
		}
	};

	static FChange Move(const char* name, f32 x, f32 y)
	{
		return [=](Scene& s) { s[name].Transform(FAffineTransform::Translation(FVec2(x, y))); };
	}

	static const FChange kSlideOut = Move("card", 220, 0);
	static const FChange kSlideBack = Move("card", 0, 0);

	static void RotatePanel(Scene& s) { s["panel"].Transform(FAffineTransform::Rotation(0.6f)); }
	static void PanelHasLayer(Scene& s) { s.Get<TestBox>("panel").ForcePaintBoundary(true); }

	TEST_F(MovingCardTest, MovesInsideThePanel)
	{
		CheckHitsAndCompare({ Move("card", 30, 30) }, { { { 105, 105 }, "card" } });
	}

	TEST_F(MovingCardTest, SlidesOut)
	{
		CheckHitsAndCompare({ kSlideOut }, { { { 300, 80 }, "card" }, { { 275, 55 }, "badge" }, { { 45, 45 }, "panel" } });
	}

	TEST_F(MovingCardTest, RotatesAndGrowsOut)
	{
		CheckHitsAndCompare({ [](Scene& s) { s["card"].Transform(FAffineTransform::Rotation(0.7f) * FAffineTransform::Scale(FVec2(4, 4))); } }, {});
	}

	TEST_F(MovingCardTest, SomethingInsideSlidesOut)
	{
		CheckHitsAndCompare({ Move("badge", 250, 60) }, { { { 305, 115 }, "badge" } });
	}

	TEST_F(MovingCardTest, SomethingInsideGrowsOut)
	{
		CheckHitsAndCompare({ [](Scene& s) { s.Get<TestBox>("badge").Size = FVec2(280, 20); s["badge"].Width(280); } }, { { { 320, 60 }, "badge" } });
	}

	TEST_F(MovingCardTest, AddedChildSticksOut)
	{
		CheckHitsAndCompare({ [](Scene& s) { s.Get<TestBox>("card").AddChildWidget(MakeBox("new", 230, 0, 40, 40)); } }, { { { 290, 60 }, "new" } });
	}

	TEST_F(MovingCardTest, SlidesOutThenBack)
	{
		CheckHitsAndCompare({ kSlideOut, kSlideBack }, { { { 300, 80 }, "root" }, { { 45, 85 }, "card" } });
	}

	TEST_F(MovingCardTest, SlidesOutInSmallSteps)
	{
		std::vector<FChange> steps;
		for (int i = 1; i <= 40; i++)
			steps.push_back(Move("card", i * 6.0f, i * 3.0f));
		CheckHits(steps, { { { 320, 205 }, "card" } });

		auto namesOnGrid = [this]
		{
			std::vector<std::string> names;
			for (f32 y = 3.3f; y < 400; y += 7)
				for (f32 x = 3.3f; x < 400; x += 7)
				{
					FWidget* hit = WidgetAt({ x, y });
					names.push_back(hit ? hit->GetName().ToString().CStr() : "nothing");
				}
			return names;
		};
		const std::vector<std::string> afterSmallSteps = namesOnGrid();

		// CheckConsistent would compare all 40 steps, which is slow. Only the last one matters here.
		Ref<FWidget> fresh = Build({});
		Scene scene(fresh);
		steps.back()(scene);
		Show(fresh);
		EXPECT_EQ(afterSmallSteps, namesOnGrid());
	}

	TEST_F(MovingCardTest, PanelHasItsOwnLayer)
	{
		CheckHitsAndCompare({ kSlideOut }, { { { 300, 80 }, "card" } }, PanelHasLayer);
	}

	TEST_F(MovingCardTest, PanelIsRotated)
	{
		CheckHitsAndCompare({ kSlideOut }, {}, RotatePanel);
	}

	TEST_F(MovingCardTest, RotatedPanelHasItsOwnLayer)
	{
		CheckHitsAndCompare({ kSlideOut }, {}, [](Scene& s) { RotatePanel(s); PanelHasLayer(s); });
	}

	TEST_F(MovingCardTest, PanelClips)
	{
		CheckHitsAndCompare({ kSlideOut }, { { { 300, 80 }, "root" } }, [](Scene& s) { s.Get<TestBox>("panel").ClipContent(true); });
	}

	TEST_F(MovingCardTest, StackAboveThePanelClips)
	{
		CheckHitsAndCompare({ kSlideOut }, { { { 300, 80 }, "root" } }, [](Scene& s) { s.Get<TestBox>("stack").ClipContent(true); });
	}

	TEST_F(MovingCardTest, HitBoxDoesNotKeepGrowing)
	{
		Ref<FWidget> root = Build({});
		Show(root);
		Scene scene(root);
		const FRect start = HitBoxOf(scene["panel"]);

		kSlideOut(scene);
		Tick();
		const FRect once = HitBoxOf(scene["panel"]);
		EXPECT_GT(once.GetWidth(), start.GetWidth());

		for (int i = 0; i < 100; i++)
		{
			kSlideBack(scene);
			Tick();
			kSlideOut(scene);
			Tick();
		}
		EXPECT_TRUE(HitBoxOf(scene["panel"]) == once);
	}

	TEST_F(MovingCardTest, RepaintingThePanelResetsItsHitBox)
	{
		Ref<FWidget> root = Build({});
		Show(root);
		Scene scene(root);
		const FRect start = HitBoxOf(scene["panel"]);

		kSlideOut(scene);
		Tick();
		kSlideBack(scene);
		Tick();
		scene["panel"].MarkPaintDirty();
		Tick();

		EXPECT_TRUE(HitBoxOf(scene["panel"]) == start);
	}
}
