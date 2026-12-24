#include "Support/Compare.h"
#include "Support/Internals.h"
#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	// Each widget here is broken on purpose, to prove the comparison can fail.

	class LayerColorBox : public TestBox
	{
		FUSION_CLASS(LayerColorBox, TestBox)
	public:
		void Paint(FPainter& painter) override
		{
			Color = IsPaintBoundary() ? FColor(1, 0, 0) : FColor(0, 0, 1);
			Super::Paint(painter);
		}
	};

	class LayerSizeBox : public TestBox
	{
		FUSION_CLASS(LayerSizeBox, TestBox)
	public:
		void ArrangeContent(FVec2 size) override
		{
			Super::ArrangeContent(size);
			ArrangeContentBase(IsPaintBoundary() ? Size + FVec2(10, 0) : Size);
		}
	};

	class PaintsOnceBox : public TestBox
	{
		FUSION_CLASS(PaintsOnceBox, TestBox)
	public:
		void Paint(FPainter& painter) override
		{
			Super::Paint(painter);
			if (PaintCount == 2)
				SelfHitTestEnabled(false);
		}
	};

	template<class TBox>
	static Ref<TestBox> Broken()
	{
		Ref<TBox> box = NewObject<TBox>(nullptr);
		box->Name("broken");
		box->Color = FColor(0, 1, 0);
		box->Place = FVec2(50, 50);
		box->Size = FVec2(100, 100);
		return box;
	}

	static Ref<TestBox> Root(std::vector<Ref<TestBox>> children)
	{
		return MakeBox("root", FRect(FVec2(0, 0), FVec2(800, 600)), children);
	}

	static Ref<FWidget> PanelWithCard()
	{
		return Root({ MakeBox("panel", FRect(FVec2(20, 20), FVec2(220, 220)),
			{ MakeBox("card", FRect(FVec2(10, 10), FVec2(60, 60))) }) });
	}

	static bool AnyLineHas(const std::vector<std::string>& lines, std::initializer_list<const char*> parts)
	{
		return std::ranges::any_of(lines, [&](const std::string& line)
		{
			return std::ranges::all_of(parts, [&](const char* part) { return line.find(part) != std::string::npos; });
		});
	}

	static std::string Join(const std::vector<std::string>& lines)
	{
		std::string all = "Lines were:";
		for (const std::string& line : lines)
			all += "\n  " + line;
		return all;
	}

	TEST(CompareTest, AnyWidgetCanHaveItsOwnLayer)
	{
		FTestApp app;
		Ref<FLabel> label = NewObject<FLabel>(nullptr);
		Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
		stack->AddChildWidget(label);
		app.Open(stack);

		SetOwnLayer(*label, true);
		EXPECT_TRUE(label->IsPaintBoundary());
		SetOwnLayer(*label, false);
		EXPECT_FALSE(label->IsPaintBoundary());
	}

	TEST(CompareTest, SameSceneHasNoDifferences)
	{
		auto build = []() -> Ref<FWidget>
		{
			Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
			Ref<FLabel> label = NewObject<FLabel>(nullptr);
			label->Text("Hello from a label");
			stack->AddChildWidget(label);
			stack->AddChildWidget(PanelWithCard());
			return stack;
		};
		const auto lines = FindDifferences(build);
		EXPECT_TRUE(lines.empty()) << Join(lines);
	}

	TEST(CompareTest, FindsDrawingThatDependsOnLayers)
	{
		const auto lines = FindDifferences([] { return Root({ Broken<LayerColorBox>() }); });
		EXPECT_TRUE(AnyLineHas(lines, { "at the start", "\"broken\" in its own layer", "drawing" })) << Join(lines);
		EXPECT_FALSE(AnyLineHas(lines, { "clicks" })) << Join(lines);
	}

	TEST(CompareTest, FindsLayoutThatDependsOnLayers)
	{
		const auto lines = FindDifferences([] { return Root({ Broken<LayerSizeBox>() }); });
		EXPECT_TRUE(AnyLineHas(lines, { "\"broken\" in its own layer", "layout" })) << Join(lines);
	}

	static const FChange kForgetsToRepaint = [](Scene& s) { s.Get<TestBox>("card").Color = FColor(1, 1, 1); };

	TEST(CompareTest, FindsDrawingThatDependsOnHistory)
	{
		const auto lines = FindDifferences(PanelWithCard, { kForgetsToRepaint });
		EXPECT_TRUE(AnyLineHas(lines, { "after change 1", "built fresh", "drawing" })) << Join(lines);
	}

	TEST(CompareTest, FindsClicksThatDependOnHistory)
	{
		const auto lines = FindDifferences([] { return Root({ Broken<PaintsOnceBox>() }); },
			{ [](Scene& s) { s["broken"].MarkPaintDirty(); } });
		EXPECT_TRUE(AnyLineHas(lines, { "after change 1", "built fresh", "clicks differ", "expected broken, got root" })) << Join(lines);
	}

	TEST(CompareTest, MatchesAddedRemovedAndMovedWidgets)
	{
		const auto lines = FindDifferences(PanelWithCard, {
			[](Scene& s) { s.Get<TestBox>("panel").AddChildWidget(MakeBox("new", FRect(FVec2(40, 40), FVec2(90, 90)))); },
			[](Scene& s) { s.Get<TestBox>("panel").SetChildIndex(&s["new"], 0); },
			[](Scene& s) { s.Get<TestBox>("panel").RemoveChildWidget(&s["card"]); },
		});
		EXPECT_TRUE(lines.empty()) << Join(lines);
	}

	TEST(CompareTest, UnknownNameIsExplained)
	{
		const auto lines = FindDifferences(PanelWithCard, { [](Scene& s) { s["crad"].Opacity(1); } });
		EXPECT_TRUE(AnyLineHas(lines, { "crad", "card" })) << Join(lines);
	}

	TEST(CompareTest, RepeatedNameIsExplained)
	{
		const auto lines = FindDifferences([] { return Root({ MakeBox("card", {}), MakeBox("card", {}) }); },
			{ [](Scene& s) { s["card"].Opacity(1); } });
		EXPECT_TRUE(AnyLineHas(lines, { "more than one", "card" })) << Join(lines);
	}

	TEST(CompareTest, SkippedCheckIsNotRun)
	{
		const auto lines = FindDifferences(PanelWithCard, { kForgetsToRepaint }, { .SkipHistory = "broken on purpose" });
		EXPECT_TRUE(lines.empty()) << Join(lines);
	}

	class LayerInPlainParentBox : public TestBox
	{
		FUSION_CLASS(LayerInPlainParentBox, TestBox)
	public:
		void Paint(FPainter& painter) override
		{
			Ref<FWidget> parent = GetParentWidget();
			Color = IsPaintBoundary() && parent && !parent->IsPaintBoundary() ? FColor(1, 0, 0) : FColor(0, 0, 1);
			Super::Paint(painter);
		}
	};

	TEST(CompareTest, AddedWidgetGetsItsOwnLayerToo)
	{
		// The second change moves the new widget, so its place among its siblings can't be used to find it again.
		const auto lines = FindDifferences(PanelWithCard, {
			[](Scene& s) { s.Get<TestBox>("panel").AddChildWidget(Broken<LayerInPlainParentBox>()); },
			[](Scene& s) { s.Get<TestBox>("panel").SetChildIndex(&s["broken"], 0); },
		});
		EXPECT_TRUE(AnyLineHas(lines, { "after change 1", "\"broken\" in its own layer", "drawing" })) << Join(lines);
		EXPECT_TRUE(AnyLineHas(lines, { "after change 2", "\"broken\" in its own layer", "drawing" })) << Join(lines);
	}

	TEST(CompareTest, UnnamedWidgetIsDescribedByWhereItIs)
	{
		auto build = []
		{
			Ref<LayerColorBox> box = NewObject<LayerColorBox>(nullptr);
			box->Size = FVec2(100, 100);
			return Root({ box });
		};
		const auto lines = FindDifferences(build);
		EXPECT_TRUE(AnyLineHas(lines, { "with \"LayerColorBox root/0\" in its own layer" })) << Join(lines);

		const auto names = FindDifferences(build, { [](Scene& s) { s["crad"].Opacity(1); } });
		ASSERT_EQ(names.size(), 1);
		EXPECT_TRUE(names[0].ends_with("The names are: root")) << Join(names);
	}

	TEST(CompareTest, EmptySceneIsReported)
	{
		EXPECT_TRUE(AnyLineHas(FindDifferences([] { return Ref<FWidget>(); }), { "draws nothing" }));
		EXPECT_TRUE(AnyLineHas(FindDifferences([] { return MakeBox("root", 0, 0, 0, 0); }), { "draws nothing" }));
	}

	class ErrorOnCloseBox : public TestBox
	{
		FUSION_CLASS(ErrorOnCloseBox, TestBox)
	public:
		~ErrorOnCloseBox() { FUSION_LOG_ERROR("Widget", "on purpose, while closing"); }
	};

	TEST(CompareTest, ErrorsWhileClosingAreReported)
	{
		const auto lines = FindDifferences([] { return Root({ Broken<ErrorOnCloseBox>() }); }, {}, { .SkipLayers = "not needed here" });
		EXPECT_TRUE(AnyLineHas(lines, { "logged 1 errors" })) << Join(lines);
	}

	TEST(CompareTest, ClipSoftnessIsCompared)
	{
		FCover once, twice;
		once.ClipAlpha = 0.8f;
		twice.ClipAlpha = 0.64f;
		EXPECT_FALSE(once.Matches(twice));
		EXPECT_TRUE(once.Matches(once));
	}
}
