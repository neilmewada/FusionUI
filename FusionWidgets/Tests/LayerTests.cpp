#include "Support/Compare.h"
#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	using FBoxes = std::vector<Ref<TestBox>>;

	// Every box covers this point, so what's drawn there shows the whole drawing order.
	static constexpr FVec2 kSharedPoint = FVec2(25.3f, 20.1f);

	class LayerTest : public FWidgetTest
	{
	protected:

		//! @brief The boxes drawn at the shared point, from back to front.
		std::string DrawingOrder(TestBox& root)
		{
			std::string order;
			for (const FCover& cover : FFrameReader(LastFrame()).CoversAt(kSharedPoint))
			{
				const std::string name = NameByColor(root, FColor(cover.Color.x, cover.Color.y, cover.Color.z));
				order += (order.empty() ? "" : " > ") + (name.empty() ? std::string("?") : name);
			}
			return order;
		}

		//! @brief Checks the drawing order after the changes, and that no version of the scene looks different along the way.
		void CheckOrder(const std::function<Ref<TestBox>()>& build, const std::vector<FChange>& changes, const std::string& expected)
		{
			Ref<TestBox> root = build();
			Show(root);

			for (const FChange& change : changes)
			{
				Scene scene(root);
				change(scene);
				Tick();
			}
			EXPECT_EQ(DrawingOrder(*root), expected);

			Tick();
			EXPECT_EQ(DrawingOrder(*root), expected) << "one frame later";

			CheckConsistent(build, changes);
		}

	private:

		static std::string NameByColor(TestBox& box, const FColor& color)
		{
			if (SameColor(color, box.Color))
				return box.GetName().ToString().CStr();

			for (int i = 0; i < box.GetChildCount(); i++)
				if (std::string name = NameByColor(static_cast<TestBox&>(*box.GetChildAt(i)), color); !name.empty())
					return name;
			return {};
		}
	};

	static Ref<TestBox> Plain(const char* name, FBoxes children = {}) { return MakeBox(name, 0, 0, 50, 50, children); }

	static Ref<TestBox> Layer(const char* name, FBoxes children = {})
	{
		Ref<TestBox> box = Plain(name, children);
		box->ForcePaintBoundary(true);
		return box;
	}

	static Ref<TestBox> Unpainted(const char* name, FBoxes children = {})
	{
		Ref<TestBox> box = Plain(name, children);
		box->Paints = false;
		return box;
	}

	// - Repainting -

	//! @brief A widget that can't have children, such as a chart or a spinner.
	class LeafWidget : public FWidget
	{
		FUSION_CLASS(LeafWidget, FWidget)
	public:

		int PaintCount = 0;

		void Paint(FPainter&) override { PaintCount++; }
	};

	TEST_F(LayerTest, AWidgetWithoutChildrenCanHaveItsOwnLayer)
	{
		Ref<LeafWidget> leaf = NewObject<LeafWidget>(nullptr);
		Ref<TestBox> root = Plain("Root");
		root->AddChildWidget(leaf);
		Show(root);

		auto expectPaints = [&](const Ref<FWidget>& dirty, int rootPaints, int leafPaints)
		{
			Tick();
			root->PaintCount = leaf->PaintCount = 0;
			dirty->MarkPaintDirty();
			Tick();
			EXPECT_EQ(root->PaintCount, rootPaints);
			EXPECT_EQ(leaf->PaintCount, leafPaints);
		};

		expectPaints(leaf, 1, 1); // one shared layer repaints together

		leaf->ForcePaintBoundary(true);
		expectPaints(leaf, 0, 1);
		expectPaints(root, 1, 0);

		leaf->ForcePaintBoundary(false);
		expectPaints(leaf, 1, 1);
	}

	// - Drawing order -

	TEST_F(LayerTest, OrderWithOneLayer)
	{
		CheckOrder([] { return Plain("Root", { Plain("Title"), Layer("Scroll"), Plain("Status") }); }, {}, "Root > Title > Scroll > Status");
	}

	TEST_F(LayerTest, OrderWithTwoLayersSideBySide)
	{
		CheckOrder([] { return Plain("Root", { Layer("Title"), Layer("Scroll"), Plain("Status") }); }, {}, "Root > Title > Scroll > Status");
	}

	TEST_F(LayerTest, OrderWithThreeLayersSideBySide)
	{
		CheckOrder([] { return Plain("Root", { Layer("A"), Layer("B"), Layer("C"), Plain("Status") }); }, {}, "Root > A > B > C > Status");
	}

	TEST_F(LayerTest, OrderWithUnpaintedWidgetBetweenLayers)
	{
		CheckOrder([] { return Plain("Root", { Layer("A"), Unpainted("Gap"), Layer("B"), Plain("Status") }); }, {}, "Root > A > B > Status");
	}

	TEST_F(LayerTest, OrderWithPaintedWidgetBetweenLayers)
	{
		CheckOrder([] { return Plain("Root", { Layer("A"), Plain("Mid"), Layer("B"), Plain("Status") }); }, {}, "Root > A > Mid > B > Status");
	}

	TEST_F(LayerTest, OrderWithNothingPaintedBeforeTheFirstLayer)
	{
		CheckOrder([] { return Unpainted("Root", { Layer("A"), Layer("B"), Plain("Status") }); }, {}, "A > B > Status");
	}

	TEST_F(LayerTest, OrderWithLayersLast)
	{
		CheckOrder([] { return Plain("Root", { Layer("A"), Layer("B") }); }, {}, "Root > A > B");
	}

	TEST_F(LayerTest, OrderWithNestedLayers)
	{
		CheckOrder([] { return Plain("Root", { Layer("P", { Layer("A"), Layer("B"), Plain("Tail") }), Layer("Q"), Plain("Status") }); }, {},
			"Root > P > A > B > Tail > Q > Status");
	}

	// - Changes to layers -

	static const char* const kUsualOrder = "Root > A > Scroll > Status";

	static std::function<Ref<TestBox>()> Row(bool aHasLayer, bool scrollHasLayer, bool nested = false)
	{
		return [=]
		{
			Ref<TestBox> a = Plain("A", nested ? FBoxes{ Layer("Inner") } : FBoxes{});
			Ref<TestBox> scroll = Plain("Scroll"), status = Plain("Status");
			a->ForcePaintBoundary(aHasLayer);
			scroll->ForcePaintBoundary(scrollHasLayer);
			scroll->Place = FVec2(2, 2);
			status->Place = FVec2(4, 4);
			return Plain("Root", { a, scroll, status });
		};
	}

	static void Recolor(Scene& s)
	{
		s.Get<TestBox>("A").Color = FColor(0.9f, 0.1f, 0.8f);
		s["A"].MarkPaintDirty();
	}

	static FChange SetLayer(bool on)
	{
		return [on](Scene& s) { s.Get<TestBox>("A").ForcePaintBoundary(on); };
	}

	TEST_F(LayerTest, RecolorALayer)
	{
		CheckOrder(Row(true, true), { Recolor }, kUsualOrder);
	}

	TEST_F(LayerTest, OpacityBackToFull)
	{
		auto build = []
		{
			Ref<TestBox> root = Row(false, true)();
			root->GetChildAt(0)->Opacity(0.5f);
			return root;
		};
		CheckOrder(build, { [](Scene& s) { s["A"].Opacity(1.0f); Recolor(s); } }, kUsualOrder);
	}

	TEST_F(LayerTest, OpacityMakesTheOnlyLayer)
	{
		CheckOrder(Row(false, false), { [](Scene& s) { s["A"].Opacity(0.5f); Recolor(s); } }, kUsualOrder);
	}

	TEST_F(LayerTest, OpacityMakesASecondLayer)
	{
		CheckOrder(Row(false, true), { [](Scene& s) { s["A"].Opacity(0.5f); } }, kUsualOrder);
	}

	TEST_F(LayerTest, TurnOnTheOnlyLayer)
	{
		CheckOrder(Row(false, false), { [](Scene& s) { SetLayer(true)(s); Recolor(s); } }, kUsualOrder);
	}

	TEST_F(LayerTest, TurnOnASecondLayer)
	{
		CheckOrder(Row(false, true), { SetLayer(true) }, kUsualOrder);
	}

	TEST_F(LayerTest, TurnOffALayer)
	{
		CheckOrder(Row(true, true), { SetLayer(false) }, kUsualOrder);
	}

	TEST_F(LayerTest, ExcludeALayer)
	{
		CheckOrder(Row(true, true), { [](Scene& s) { s["A"].Excluded(true); } }, "Root > Scroll > Status");
	}

	TEST_F(LayerTest, SwapTwoLayers)
	{
		CheckOrder(Row(true, true), { [](Scene& s) { s.Get<TestBox>("Root").SetChildIndex(&s["A"], 1); } }, "Root > Scroll > A > Status");
	}

	TEST_F(LayerTest, TurnALayerOnThenOff)
	{
		CheckOrder(Row(false, true), { SetLayer(true), [](Scene& s) { SetLayer(false)(s); Recolor(s); } }, kUsualOrder);
	}

	TEST_F(LayerTest, ExcludeALayerThenShowIt)
	{
		CheckOrder(Row(true, true), { [](Scene& s) { s["A"].Excluded(true); }, [](Scene& s) { s["A"].Excluded(false); } }, kUsualOrder);
	}

	TEST_F(LayerTest, RemoveALayer)
	{
		CheckOrder(Row(true, true), { [](Scene& s) { s.Get<TestBox>("Root").RemoveChildWidget(&s["A"]); } }, "Root > Scroll > Status");
	}

	TEST_F(LayerTest, TurnOnALayerAroundAnother)
	{
		CheckOrder(Row(false, true, true), { SetLayer(true) }, "Root > A > Inner > Scroll > Status");
	}

	TEST_F(LayerTest, TurnOffALayerAroundAnother)
	{
		CheckOrder(Row(true, true, true), { SetLayer(false) }, "Root > A > Inner > Scroll > Status");
	}

	TEST_F(LayerTest, OpacityChangesTwiceInOneFrame)
	{
		CheckOrder(Row(false, true), { [](Scene& s) { s["A"].Opacity(0.5f); s["A"].Opacity(1.0f); s["A"].Opacity(0.3f); } }, kUsualOrder);
	}

	// Text is the first thing in this layer, so nothing has started a draw command yet.
	TEST_F(LayerTest, FirstLetterIsDrawnWhenTextComesFirst)
	{
		Ref<FLabel> label = NewObject<FLabel>(nullptr);
		label->Text("MMMM");
		Show(label);

		const IPtr<FRenderSnapshot> frame = LastFrame();

		ASSERT_EQ(frame->drawCmdArray.Size(), 1);
		EXPECT_EQ(frame->drawCmdArray[0].IndexOffset, 0);
		EXPECT_EQ(frame->drawCmdArray[0].IndexCount, 4 * 6);
	}
}
