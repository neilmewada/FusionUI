#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	class StrokedBox : public TestBox
	{
		FUSION_CLASS(StrokedBox, TestBox)
	public:

		FPen Pen;

		void Paint(FPainter& painter) override
		{
			painter.SetPen(Pen);
			painter.StrokeRect(FRect::FromSize(FVec2(10, 10), FVec2(80, 80)));
		}
	};

	class GradientPenTest : public FWidgetTest
	{
	protected:

		//! @brief Strokes a box with a gradient pen and returns the offset the shader gets.
		f32 OffsetSentToShader(EPenStyle style, EGradientSpace space, f32 offset)
		{
			Ref<StrokedBox> box = NewObject<StrokedBox>(nullptr);
			box->Size = FVec2(100, 100);
			box->Pen = FPen::Gradient(FGradient::Linear().AddStop(FColor(1, 0, 0), 0).AddStop(FColor(0, 0, 1), 1), 4);
			box->Pen.Style(style).GradientSpace(space).GradientOffset(offset);
			Show(box);

			const IPtr<FRenderSnapshot> frame = LastFrame();
			for (SizeT i = 0; i < frame->drawItemArray.GetCount(); i++)
				if (frame->drawItemArray[i].shaderType == EUIShaderType::LinearGradient)
					return frame->drawItemArray[i].data[3];

			ADD_FAILURE() << "no gradient was drawn";
			return 0;
		}
	};

	TEST_F(GradientPenTest, EveryStyleSendsTheOffset)
	{
		for (EGradientSpace space : { EGradientSpace::ArcLength, EGradientSpace::WorldSpace })
			for (EPenStyle style : { EPenStyle::Solid, EPenStyle::Dashed, EPenStyle::Dotted })
				EXPECT_FLOAT_EQ(OffsetSentToShader(style, space, 0.25f), 0.25f) << "style " << (int)style << ", space " << (int)space;
	}

	// The shader adds the offset, so adding it to the vertices as well would count it twice.
	TEST_F(GradientPenTest, OffsetIsNotInTheVertices)
	{
		OffsetSentToShader(EPenStyle::Solid, EGradientSpace::ArcLength, 0.25f);

		const IPtr<FRenderSnapshot> frame = LastFrame();
		f32 smallest = 1;
		for (SizeT i = 0; i < frame->vertexArray.GetCount(); i++)
			smallest = std::min(smallest, frame->vertexArray[i].uv.x);
		EXPECT_FLOAT_EQ(smallest, 0);
	}
}
