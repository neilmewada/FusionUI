#include "Support/Compare.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	class MeasureCounter : public FDecoratedBox
	{
		FUSION_CLASS(MeasureCounter, FDecoratedBox)
	public:

		int Measures = 0;

		FVec2 MeasureContent(FVec2 availableSize) override
		{
			Measures++;
			return Super::MeasureContent(availableSize);
		}
	};

	struct FStep
	{
		FChange Change;
		std::optional<f32> BelowY;	// where the box below should end up
	};

	//! @brief A stack of two boxes, "upper" and "below". Hiding the upper one should close the gap.
	class ExcludedTest : public FWidgetTest
	{
	protected:

		static Ref<FWidget> Build(bool ownLayer, bool fixedSize)
		{
			Ref<FDecoratedBox> inner = NewObject<FDecoratedBox>(nullptr);
			inner->Name("inner");

			Ref<MeasureCounter> upper = NewObject<MeasureCounter>(nullptr);
			upper->Name("upper");
			upper->Background(FColor(1, 0, 0));
			upper->MinWidth(50);
			upper->MinHeight(40);
			upper->Child(*inner);
			upper->ForcePaintBoundary(ownLayer);
			if (fixedSize)
			{
				upper->Width(50);
				upper->Height(40);
			}

			Ref<FDecoratedBox> below = NewObject<FDecoratedBox>(nullptr);
			below->Name("below");
			below->Background(FColor(0, 0, 1));
			below->MinWidth(50);
			below->MinHeight(40);

			Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
			stack->Name("stack");
			stack->AddChildWidget(upper);
			stack->AddChildWidget(below);

			Ref<FVerticalStack> outer = NewObject<FVerticalStack>(nullptr);
			outer->AddChildWidget(stack);
			return outer;
		}

		void CheckSteps(const std::vector<FStep>& steps, bool ownLayer = false, bool fixedSize = false)
		{
			const FBuild build = [=] { return Build(ownLayer, fixedSize); };
			Ref<FWidget> root = build();
			Show(root);

			Scene scene(root);
			FWidget& below = scene["below"];
			EXPECT_EQ(below.GetLayoutPosition().y, 40);

			std::vector<FChange> changes;
			for (const FStep& step : steps)
			{
				step.Change(scene);
				Tick();
				changes.push_back(step.Change);
				if (step.BelowY)
					EXPECT_EQ(below.GetLayoutPosition().y, *step.BelowY) << "after step " << changes.size();
			}

			Tick();
			const int measures = scene.Get<MeasureCounter>("upper").Measures;
			Tick(5);
			EXPECT_EQ(scene.Get<MeasureCounter>("upper").Measures, measures) << "layout runs when nothing changes";

			CheckConsistent(build, changes);
		}
	};

	static void Hide(Scene& s) { s["upper"].Excluded(true); }
	static void Unhide(Scene& s) { s["upper"].Excluded(false); }
	static void Nothing(Scene&) {}

	TEST_F(ExcludedTest, HideThenShow)
	{
		CheckSteps({ { Hide, 0 }, { Unhide, 40 } });
	}

	TEST_F(ExcludedTest, HideWaitShowHideShow)
	{
		CheckSteps({ { Hide, 0 }, { Nothing, 0 }, { Unhide, 40 }, { Hide, 0 }, { Unhide, 40 } });
	}

	TEST_F(ExcludedTest, HideThenShowALayer)
	{
		CheckSteps({ { Hide, 0 }, { Unhide, 40 } }, true);
	}

	TEST_F(ExcludedTest, HideThenShowAFixedSize)
	{
		CheckSteps({ { Hide, 0 }, { Nothing, 0 }, { Unhide, 40 } }, false, true);
	}

	TEST_F(ExcludedTest, HideAndShowInOneFrame)
	{
		CheckSteps({ { [](Scene& s) { Hide(s); Unhide(s); }, 40 } });
	}

	TEST_F(ExcludedTest, ResizeWhileHidden)
	{
		CheckSteps({ { Hide, 0 }, { [](Scene& s) { s["upper"].MinHeight(60); }, 0 }, { Unhide, 60 } });
	}

	TEST_F(ExcludedTest, ResizeAChildWhileHidden)
	{
		CheckSteps({ { Hide, 0 }, { [](Scene& s) { s["inner"].MinHeight(70); }, 0 }, { Unhide, 70 }, { [](Scene& s) { s["inner"].MinHeight(90); }, 90 } });
	}

	TEST_F(ExcludedTest, HideAndShowTheParentToo)
	{
		CheckSteps({ { Hide, 0 }, { [](Scene& s) { s["stack"].Excluded(true); }, {} }, { Unhide, {} }, { [](Scene& s) { s["stack"].Excluded(false); }, 40 } });
	}

	TEST_F(ExcludedTest, ResizeAfterShowing)
	{
		CheckSteps({ { Hide, 0 }, { Unhide, 40 }, { [](Scene& s) { s["upper"].MinHeight(55); }, 55 } });
	}
}
