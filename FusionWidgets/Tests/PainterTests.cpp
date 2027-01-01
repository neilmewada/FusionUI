#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

#include <cmath>

namespace Fusion::Tests
{
	class StrokedBox : public TestBox
	{
		FUSION_CLASS(StrokedBox, TestBox)
	public:

		FPen Pen;
		std::vector<FVec2> Line;	// drawn instead of the box when set

		void Paint(FPainter& painter) override
		{
			painter.SetPen(Pen);
			if (!Line.empty())
			{
				painter.PathClear();
				for (FVec2 point : Line)
					painter.PathInsert(point);
				painter.PathStroke(false);
				return;
			}
			painter.StrokeRect(FRect::FromSize(FVec2(10, 10), FVec2(80, 80)));
		}
	};

	class GradientPenTest : public FWidgetTest
	{
	protected:

		void Stroke(EPenStyle style, EGradientSpace space, f32 offset = 0, std::vector<FVec2> line = {})
		{
			Ref<StrokedBox> box = NewObject<StrokedBox>(nullptr);
			box->Size = FVec2(100, 100);
			box->Pen = FPen::Gradient(FGradient::Linear().AddStop(FColor(1, 0, 0), 0).AddStop(FColor(0, 0, 1), 1), 4);
			box->Pen.Style(style).GradientSpace(space).GradientOffset(offset);
			box->Line = std::move(line);
			Show(box);
		}

		//! @brief Strokes a box with a gradient pen and returns the offset the shader gets.
		f32 OffsetSentToShader(EPenStyle style, EGradientSpace space, f32 offset)
		{
			Stroke(style, space, offset);

			const IPtr<FRenderSnapshot> frame = LastFrame();
			for (SizeT i = 0; i < frame->drawItemArray.Size(); i++)
				if (frame->drawItemArray[i].shaderType == EUIShaderType::LinearGradient)
					return frame->drawItemArray[i].data[3];

			ADD_FAILURE() << "no gradient was drawn";
			return 0;
		}

		//! @brief The smallest and largest gradient positions that were drawn. Fails if any is infinite or not a number.
		FRect PositionsDrawn()
		{
			FRect range(FVec2(1e9f, 1e9f), FVec2(-1e9f, -1e9f));
			const IPtr<FRenderSnapshot> frame = LastFrame();
			for (SizeT i = 0; i < frame->vertexArray.Size(); i++)
			{
				const FVec2 uv = frame->vertexArray[i].uv;
				if (!std::isfinite(uv.x) || !std::isfinite(uv.y))
				{
					ADD_FAILURE() << "vertex " << i << " has the position (" << uv.x << ", " << uv.y << ")";
					break;
				}
				range = FRect(FVec2(std::min(range.left, uv.x), std::min(range.top, uv.y)), FVec2(std::max(range.right, uv.x), std::max(range.bottom, uv.y)));
			}
			return range;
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
		Stroke(EPenStyle::Solid, EGradientSpace::ArcLength, 0.25f);

		EXPECT_FLOAT_EQ(PositionsDrawn().left, 0);
	}

	TEST_F(GradientPenTest, HorizontalLineGetsTheWholeGradient)
	{
		Stroke(EPenStyle::Solid, EGradientSpace::WorldSpace, 0, { { 10, 50 }, { 90, 50 } });

		EXPECT_LE(PositionsDrawn().left, 0);
		EXPECT_GE(PositionsDrawn().right, 1);
	}

	TEST_F(GradientPenTest, VerticalLineGetsTheWholeGradient)
	{
		Stroke(EPenStyle::Solid, EGradientSpace::WorldSpace, 0, { { 50, 10 }, { 50, 90 } });

		EXPECT_LE(PositionsDrawn().top, 0);
		EXPECT_GE(PositionsDrawn().bottom, 1);
	}

	// The last side starts at 0.75. If it ran back to 0 instead of on to 1, nothing would be above 0.75.
	TEST_F(GradientPenTest, LastSideOfAnOutlineReachesTheEnd)
	{
		for (EPenStyle style : { EPenStyle::Solid, EPenStyle::Dashed, EPenStyle::Dotted })
		{
			Stroke(style, EGradientSpace::ArcLength);
			EXPECT_GT(PositionsDrawn().right, 0.95f) << "style " << (int)style;
		}
	}

	// The outline starts and ends in the top left corner.
	TEST_F(GradientPenTest, OutlineHasNoGapWhereItStartsAndEnds)
	{
		for (EGradientSpace space : { EGradientSpace::ArcLength, EGradientSpace::WorldSpace })
		{
			Stroke(EPenStyle::Solid, space);

			const FFrameReader frame(LastFrame());
			// Just beside the seam on both sides, since a point right on it belongs to the start and the end.
			for (FVec2 point : { FVec2(9, 8.8f), FVec2(8.8f, 9), FVec2(11, 10.8f), FVec2(10.8f, 11) })
				EXPECT_EQ(frame.CoversAt(point).size(), 1u) << "at (" << point.x << ", " << point.y << "), space " << (int)space;
		}
	}
}
