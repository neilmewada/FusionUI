#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	class PaintCountingBox : public FDecoratedBox
	{
		FUSION_CLASS(PaintCountingBox, FDecoratedBox)
	public:

		int PaintCount = 0;

		void Paint(FPainter& painter) override
		{
			PaintCount++;
			Super::Paint(painter);
		}
	};

	class OpacityTest : public FWidgetTest
	{
	protected:

		// Outer fills the window, with inner at its top left.
		Ref<PaintCountingBox> outer = NewObject<PaintCountingBox>(nullptr);
		Ref<PaintCountingBox> inner = NewObject<PaintCountingBox>(nullptr);

		const FVec2 inOuter{ 300, 300 }, inInner{ 50, 50 };

		void SetUp() override
		{
			FWidgetTest::SetUp();
			outer->Background(FColors::Blue);
			inner->Background(FColors::Red);
			inner->MinWidth(100);
			inner->MinHeight(100);
			inner->HAlign(EHAlign::Left);
			inner->VAlign(EVAlign::Top);
			outer->Child(*inner);
		}

		//! @brief The alpha of everything drawn at a point, from back to front.
		std::vector<f32> AlphasAt(FVec2 point) const
		{
			std::vector<f32> alphas;
			for (const FCover& cover : FFrameReader(LastFrame()).CoversAt(point))
				alphas.push_back(cover.Color.w);
			return alphas;
		}

		static void ExpectAlphas(const std::vector<f32>& actual, const std::vector<f32>& expected)
		{
			ASSERT_EQ(actual.size(), expected.size());
			for (size_t i = 0; i < actual.size(); i++)
				EXPECT_NEAR(actual[i], expected[i], 0.005f) << "cover " << i;
		}
	};

	TEST_F(OpacityTest, IsFullByDefault)
	{
		Show(outer);
		ExpectAlphas(AlphasAt(inInner), { 1, 1 });
	}

	TEST_F(OpacityTest, FadesTheWidgetButNotItsParent)
	{
		inner->Opacity(0.5f);
		Show(outer);

		ExpectAlphas(AlphasAt(inInner), { 1, 0.5f });
		ExpectAlphas(AlphasAt(inOuter), { 1 });
	}

	// Every piece is faded on its own, so the parent shows through the child.
	TEST_F(OpacityTest, FadesTheChildrenToo)
	{
		outer->Opacity(0.5f);
		Show(outer);

		ExpectAlphas(AlphasAt(inInner), { 0.5f, 0.5f });
	}

	TEST_F(OpacityTest, MultipliesWithTheParents)
	{
		outer->Opacity(0.5f);
		inner->Opacity(0.5f);
		Show(outer);

		ExpectAlphas(AlphasAt(inInner), { 0.5f, 0.25f });
	}

	TEST_F(OpacityTest, MultipliesWithTheColor)
	{
		inner->Background(FColor(1, 0, 0, 0.5f));
		inner->Opacity(0.5f);
		Show(outer);

		ExpectAlphas(AlphasAt(inInner), { 1, 0.25f });
	}

	TEST_F(OpacityTest, FadesText)
	{
		Ref<FLabel> label = NewObject<FLabel>(nullptr);
		label->Text("MMMM");
		label->Opacity(0.5f);
		Show(label);

		int found = 0;
		const FFrameReader frame(LastFrame());
		for (f32 y = 0.5f; y < 600; y += 4)
			for (f32 x = 0.5f; x < 800; x += 4)
				for (const FCover& cover : frame.CoversAt(FVec2(x, y)))
				{
					EXPECT_EQ(cover.Shader, EUIShaderType::SDFText);
					EXPECT_NEAR(cover.Color.w, 0.5f, 0.005f);
					found++;
				}
		EXPECT_GT(found, 0);
	}

	TEST_F(OpacityTest, ZeroIsInvisible)
	{
		outer->Opacity(0);
		Show(outer);
		EXPECT_TRUE(AlphasAt(inInner).empty());

		outer->Opacity(1);
		Tick();
		ExpectAlphas(AlphasAt(inInner), { 1, 1 });
	}

	TEST_F(OpacityTest, StaysBetweenZeroAndOne)
	{
		inner->Opacity(-2);
		EXPECT_FLOAT_EQ(inner->Opacity(), 0);
		inner->Opacity(3);
		EXPECT_FLOAT_EQ(inner->Opacity(), 1);
	}

	TEST_F(OpacityTest, ChangingItIsAFrameButNotARepaint)
	{
		outer->Opacity(0.5f);
		Show(outer);
		Tick(3);
		const int outerPaints = outer->PaintCount, innerPaints = inner->PaintCount;

		outer->Opacity(0.3f);
		EXPECT_EQ(FramesIn(5), 1);
		ExpectAlphas(AlphasAt(inInner), { 0.3f, 0.3f });
		EXPECT_EQ(outer->PaintCount, outerPaints);
		EXPECT_EQ(inner->PaintCount, innerPaints);
	}

	TEST_F(OpacityTest, FadesWhileAnimated)
	{
		Show(outer);

		FAnimate_Tween(inner, Opacity).From(1.0f).To(0.0f).Duration(1.0f).Easing(EEasingType::Linear).Play()->Tick(0.5f);
		Tick();

		const std::vector<f32> alphas = AlphasAt(inInner);
		ASSERT_EQ(alphas.size(), 2u);
		EXPECT_NEAR(alphas[1], inner->Opacity(), 0.005f);
		EXPECT_LT(alphas[1], 0.55f);
	}

	TEST_F(OpacityTest, FadesAnOverlayOnItsOwn)
	{
		outer->Opacity(0.5f);
		Show(outer);

		Ref<FOverlaySurface> overlay = NewObject<FOverlaySurface>(nullptr);
		ASSERT_TRUE(GetSurface()->AddChildSurface(overlay));
		Ref<FDecoratedBox> content = NewObject<FDecoratedBox>(nullptr);
		content->Background(FColors::Green);
		content->Opacity(0.2f);
		overlay->SetOwningWidget(content);
		overlay->SetSize(FVec2(100, 100));
		overlay->SetPositionInParent(FVec2(400, 400));
		Tick();

		// A popup is not inside the widget that opened it.
		ExpectAlphas(AlphasAt(FVec2(450, 450)), { 0.5f, 0.2f });
	}
}
