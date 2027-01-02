#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

#include <cmath>
#include <optional>

namespace Fusion::Tests
{
	class StrokedBox : public TestBox
	{
		FUSION_CLASS(StrokedBox, TestBox)
	public:

		FPen Pen;
		std::vector<FVec2> Line;	// drawn instead of the box when set
		bool IsClosed = false;
		bool AntiAliased = true;
		FAffineTransform Transform = FAffineTransform::Identity();
		std::optional<FRect> Clip;

		void Paint(FPainter& painter) override
		{
			painter.SetPen(Pen);
			if (!Line.empty())
			{
				painter.SetAntiAliasing(AntiAliased);
				if (Clip)
					painter.PushClip(*Clip, FRectangle());
				painter.PushTransform(Transform);
				painter.PathClear();
				for (FVec2 point : Line)
					painter.PathInsert(point);
				painter.PathStroke(IsClosed);
				painter.PopTransform();
				if (Clip)
					painter.PopClip();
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
			FPen pen = FPen::Gradient(FGradient::Linear().AddStop(FColor(1, 0, 0), 0).AddStop(FColor(0, 0, 1), 1), 4);
			Stroke(pen.Style(style).GradientSpace(space).GradientOffset(offset), std::move(line));
		}

		void Stroke(const FPen& pen, std::vector<FVec2> line = {})
		{
			Ref<StrokedBox> box = NewObject<StrokedBox>(nullptr);
			box->Size = FVec2(100, 100);
			box->Pen = pen;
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
					return frame->drawItemArray[i].gradientOffset;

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

	TEST_F(GradientPenTest, AnimatingKeepsTheGradientSpace)
	{
		const FPen solid(FColors::Green, 4);
		const FPen arcLength = FPen::Gradient(FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1), 4);
		const FPen worldSpace = FPen(arcLength).GradientSpace(EGradientSpace::WorldSpace);

		auto spaceAt = [] (const FPen& from, const FPen& to, f32 t) { return FAnimatable<FPen>::Lerp(from, to, t).GetGradientSpace(); };

		// A solid pen has no gradient, so its own space must not count.
		for (f32 t : { 0.0f, 0.3f, 0.7f, 1.0f })
		{
			EXPECT_EQ(spaceAt(worldSpace, worldSpace, t), EGradientSpace::WorldSpace) << t;
			EXPECT_EQ(spaceAt(solid, worldSpace, t), EGradientSpace::WorldSpace) << t;
			EXPECT_EQ(spaceAt(worldSpace, solid, t), EGradientSpace::WorldSpace) << t;
		}

		EXPECT_EQ(spaceAt(arcLength, worldSpace, 0.3f), EGradientSpace::ArcLength);
		EXPECT_EQ(spaceAt(arcLength, worldSpace, 0.7f), EGradientSpace::WorldSpace);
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

	// Each side is 80 long, a multiple of both patterns, so every corner is at the same place in the pattern.
	TEST_F(GradientPenTest, DashesAndDotsGoAroundCorners)
	{
		const FGradient gradient = FGradient::Linear().AddStop(FColor(1, 0, 0), 0).AddStop(FColor(0, 0, 1), 1);
		const FPen dashed = FPen::Dashed(FColors::White, 4, 30, 10).DashPhase(15);
		const FPen dotted = FPen::Dotted(FColors::White, 4, 8).DashPhase(1);

		FPen pens[] = { dashed, dotted, FPen::Gradient(gradient, 4), FPen::Gradient(gradient, 4) };
		pens[2].Style(EPenStyle::Dashed).DashLength(30).DashGap(10).DashPhase(15).GradientSpace(EGradientSpace::ArcLength);
		pens[3].Style(EPenStyle::Dashed).DashLength(30).DashGap(10).DashPhase(15).GradientSpace(EGradientSpace::WorldSpace);

		for (int i = 0; i < 4; i++)
		{
			Stroke(pens[i]);

			const FFrameReader frame(LastFrame());
			for (FVec2 point : { FVec2(9, 8.8f), FVec2(8.8f, 9), FVec2(91, 8.8f), FVec2(91.2f, 9), FVec2(91, 91.2f), FVec2(91.2f, 91), FVec2(9, 91.2f), FVec2(8.8f, 91) })
				EXPECT_EQ(frame.CoversAt(point).size(), 1u) << "pen " << i << " at (" << point.x << ", " << point.y << ")";
		}
	}

	TEST_F(GradientPenTest, CornersInAGapStayEmpty)
	{
		// The second one ends its dash exactly at the corner.
		for (f32 phase : { 35.0f, 30.0f })
		{
			Stroke(FPen::Dashed(FColors::White, 4, 30, 10).DashPhase(phase));

			const FFrameReader frame(LastFrame());
			for (FVec2 point : { FVec2(9, 8.8f), FVec2(8.8f, 9), FVec2(91, 8.8f), FVec2(91.2f, 9), FVec2(91, 91.2f), FVec2(91.2f, 91), FVec2(9, 91.2f), FVec2(8.8f, 91) })
				EXPECT_TRUE(frame.CoversAt(point).empty()) << "phase " << phase << " at (" << point.x << ", " << point.y << ")";
		}
	}

	class PenCapTest : public FWidgetTest
	{
	protected:

		using FLine = std::vector<FVec2>;

		Ref<StrokedBox> box = NewObject<StrokedBox>(nullptr);

		//! @brief Half transparent, so drawing something twice would be visible.
		const FColor color = FColor(1, 1, 1, 0.5f);

		void SetUp() override
		{
			FWidgetTest::SetUp();
			box->Size = FVec2(100, 100);
		}

		FFrameReader Stroke(const FPen& pen, FLine line, f32 scale = 1.0f)
		{
			box->Pen = pen;
			box->Line = std::move(line);
			Show(box, { 800, 600 }, scale);
			return FFrameReader(LastFrame());
		}

		static f32 DistanceToSegment(FVec2 point, FVec2 a, FVec2 b)
		{
			const FVec2 ab = b - a, ap = point - a;
			const f32 lengthSquared = ab.x * ab.x + ab.y * ab.y;
			const f32 t = lengthSquared > 0 ? std::clamp((ap.x * ab.x + ap.y * ab.y) / lengthSquared, 0.0f, 1.0f) : 0.0f;
			return FVec2::Distance(point, a + ab * t);
		}

		//! @brief Every point close enough to one of the lines has to be drawn exactly once, and every other point not at all.
		static void ExpectRoundLines(const FFrameReader& frame, const std::vector<FLine>& lines, f32 thickness, const std::string& what)
		{
			int wrong = 0;
			for (f32 y = 1.137f; y < 100; y += 0.917f)
			{
				for (f32 x = 1.093f; x < 100; x += 0.917f)
				{
					f32 distance = 1e9f;
					for (const FLine& line : lines)
						for (size_t i = 0; i + 1 < line.size(); i++)
							distance = std::min(distance, DistanceToSegment(FVec2(x, y), line[i], line[i + 1]));

					// The edge itself fades out over a pixel.
					if (std::abs(distance - thickness * 0.5f) < 1.0f)
						continue;

					const size_t expected = distance < thickness * 0.5f ? 1 : 0;
					const size_t actual = frame.CoversAt(FVec2(x, y)).size();
					if (actual != expected && wrong++ == 0)
						ADD_FAILURE() << what << ": drawn " << actual << " times instead of " << expected << " at (" << x << ", " << y << ")";
				}
			}
			EXPECT_EQ(wrong, 0) << what;
		}
	};

	TEST_F(PenCapTest, IsFlatByDefault)
	{
		const FFrameReader frame = Stroke(FPen(color, 20), { { 30, 50 }, { 70, 50 } });

		EXPECT_EQ(FPen().GetCap(), EPenCap::Flat);
		EXPECT_EQ(frame.CoversAt(FVec2(69, 51)).size(), 1u);
		EXPECT_TRUE(frame.CoversAt(FVec2(71, 51)).empty());
		EXPECT_TRUE(frame.CoversAt(FVec2(29, 51)).empty());
	}

	TEST_F(PenCapTest, SolidLineInEveryDirection)
	{
		for (bool antiAliased : { true, false })
		{
			for (int degrees = 0; degrees < 360; degrees += 35)
			{
				box->AntiAliased = antiAliased;
				const f32 angle = (f32)degrees * FMath::PI / 180.0f;
				const FLine line = { FVec2(50, 50), FVec2(50, 50) + FVec2(std::cos(angle), std::sin(angle)) * 30 };
				ExpectRoundLines(Stroke(FPen(color, 20).Cap(EPenCap::Round), line), { line }, 20, std::format("{} degrees, smooth {}", degrees, antiAliased));
			}
		}
	}

	TEST_F(PenCapTest, EveryThicknessAndScreenScale)
	{
		const FLine line = { { 30, 50 }, { 70, 50 } };
		for (f32 scale : { 1.0f, 1.5f })
			for (f32 thickness : { 1.5f, 2.0f, 3.0f, 7.0f, 40.0f })
				ExpectRoundLines(Stroke(FPen(color, thickness).Cap(EPenCap::Round), line, scale), { line }, thickness, std::format("thickness {}, scale {}", thickness, scale));
	}

	// Lines up to 1 thick have no solid part at the sides, only the fading.
	TEST_F(PenCapTest, ThinLine)
	{
		const FFrameReader frame = Stroke(FPen(FColors::White, 1).Cap(EPenCap::Round), { { 30, 50 }, { 70, 50 } });

		EXPECT_EQ(frame.CoversAt(FVec2(70.4f, 50.1f)).size(), 1u);
		EXPECT_TRUE(frame.CoversAt(FVec2(71.1f, 50.1f)).empty());
	}

	// With a gap of 4, the round ends would overlap.
	TEST_F(PenCapTest, EachDashIsRound)
	{
		for (f32 gap : { 4.0f, 12.0f, 20.0f })
		{
			std::vector<FLine> dashes;
			for (f32 x = 15; x < 85; x += 10 + gap)
				dashes.push_back({ { x, 50 }, { std::min(x + 10, 85.0f), 50 } });

			ExpectRoundLines(Stroke(FPen::Dashed(color, 12, 10, gap).Cap(EPenCap::Round), { { 15, 50 }, { 85, 50 } }), dashes, 12, std::format("gap {}", gap));
		}
	}

	TEST_F(PenCapTest, DashesWithoutAGapAreOneLine)
	{
		const FLine line = { { 15, 50 }, { 85, 50 } };
		ExpectRoundLines(Stroke(FPen::Dashed(color, 12, 10, 0).Cap(EPenCap::Round), line), { line }, 12, "gap 0");
	}

	TEST_F(PenCapTest, DashesMeetingAroundACorner)
	{
		// The gap is at the corner, and too small for both round ends.
		const FFrameReader frame = Stroke(FPen::Dashed(color, 12, 34, 12).Cap(EPenCap::Round), { { 20, 30 }, { 60, 30 }, { 60, 70 } });
		ExpectRoundLines(frame, { { { 20, 30 }, { 54, 30 } }, { { 60, 36 }, { 60, 70 } } }, 12, "corner");
	}

	TEST_F(PenCapTest, DashesWithoutALengthAreDots)
	{
		std::vector<FLine> dots;
		for (f32 x = 15; x < 85; x += 16)
			dots.push_back({ { x, 50 }, { x, 50 } });

		ExpectRoundLines(Stroke(FPen::Dashed(color, 10, 0, 16).Cap(EPenCap::Round), { { 15, 50 }, { 85, 50 } }), dots, 10, "length 0");

		// Used to hang, because neither the dash nor the gap got any further.
		const FLine line = { { 15, 50 }, { 85, 50 } };
		ExpectRoundLines(Stroke(FPen::Dashed(color, 10, 0, 0).Cap(EPenCap::Round), line), { line }, 10, "length 0, gap 0");
	}

	TEST_F(PenCapTest, NegativePhaseContinuesThePattern)
	{
		for (EPenCap cap : { EPenCap::Flat, EPenCap::Round })
		{
			auto isDrawnAt = [&] (f32 phase)
			{
				const FFrameReader frame = Stroke(FPen::Dashed(color, 4, 10, 20).DashPhase(phase).Cap(cap), { { 15, 50 }, { 85, 50 } });
				std::vector<bool> drawn;
				for (f32 x = 10.3f; x < 90; x++)
					drawn.push_back(!frame.CoversAt(FVec2(x, 50.1f)).empty());
				return drawn;
			};
			EXPECT_EQ(isDrawnAt(-12), isDrawnAt(18));
		}
	}

	// Dots are 2 long, and a round one is a circle around its middle.
	TEST_F(PenCapTest, DotsAreCircles)
	{
		for (f32 gap : { 4.0f, 14.0f })
		{
			std::vector<FLine> dots;
			for (f32 x = 16; x < 85; x += 2 + gap)
				dots.push_back({ { x, 50 }, { x, 50 } });

			ExpectRoundLines(Stroke(FPen::Dotted(color, 10, gap).Cap(EPenCap::Round), { { 15, 50 }, { 84.9f, 50 } }), dots, 10, std::format("gap {}", gap));
		}
	}

	// The pattern is halfway through a dot where the outline starts, so that dot is drawn in two parts.
	TEST_F(PenCapTest, DotWhereAnOutlineStartsIsOneCircle)
	{
		box->IsClosed = true;
		const FPen pen = FPen::Dotted(color, 8, 18).DashPhase(1).Cap(EPenCap::Round);
		const FFrameReader frame = Stroke(pen, { { 50, 20 }, { 80, 20 }, { 80, 80 }, { 20, 80 }, { 20, 20 } });

		std::vector<FLine> dots;
		for (f32 x : { 30.0f, 50.0f, 70.0f })
			for (f32 y : { 20.0f, 80.0f })
				dots.push_back({ { x, y }, { x, y } });
		for (f32 y : { 30.0f, 50.0f, 70.0f })
			for (f32 x : { 20.0f, 80.0f })
				dots.push_back({ { x, y }, { x, y } });
		ExpectRoundLines(frame, dots, 8, "dots");
	}

	TEST_F(PenCapTest, ClosedOutlineHasNoEnds)
	{
		box->IsClosed = true;
		const FLine square = { { 20, 20 }, { 80, 20 }, { 80, 80 }, { 20, 80 } };

		for (bool hasGradient : { false, true })
		{
			FPen pen = hasGradient ? FPen::Gradient(FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1), 8) : FPen(color, 8);
			Stroke(pen, square);
			const SizeT flat = LastFrame()->vertexArray.Size();
			Stroke(pen.Cap(EPenCap::Round), square);
			EXPECT_EQ(LastFrame()->vertexArray.Size(), flat) << "gradient " << hasGradient;
		}
	}

	// A progress ring: the two ends come close, overlap and then touch.
	TEST_F(PenCapTest, EndsThatMeetAreNotDrawnTwice)
	{
		for (f32 progress : { 0.5f, 0.97f, 0.99f, 1.0f })
		{
			FLine ring;
			for (int i = 0; i <= 90; i++)
			{
				const f32 angle = FMath::PI * 2.0f * progress * (f32)i / 90.0f;
				ring.push_back(FVec2(50, 50) + FVec2(std::cos(angle), std::sin(angle)) * 30);
			}
			ExpectRoundLines(Stroke(FPen(color, 12).Cap(EPenCap::Round), ring), { ring }, 12, std::format("{} of a ring", progress));
		}
	}

	// The ends of a ring made of few parts are slanted, so they overlap on the inside unless they are joined.
	TEST_F(PenCapTest, FullRingHasNoSeam)
	{
		FLine ring;
		for (int i = 0; i <= 14; i++)
		{
			const f32 angle = FMath::PI * 2.0f * (f32)i / 14.0f;
			ring.push_back(FVec2(50, 50) + FVec2(std::cos(angle), std::sin(angle)) * 30);
		}
		const FFrameReader frame = Stroke(FPen(color, 20).Cap(EPenCap::Round), ring);

		for (f32 x = 71.5f; x < 89; x += 0.7f)
			for (f32 y : { 49.7f, 49.9f, 50.1f, 50.3f })
				EXPECT_EQ(frame.CoversAt(FVec2(x, y)).size(), 1u) << "at (" << x << ", " << y << ")";
	}

	TEST_F(PenCapTest, LineWithoutLengthIsADot)
	{
		const FLine point = { { 50, 50 }, { 50, 50 } };
		for (bool isClosed : { false, true })
		{
			box->IsClosed = isClosed;
			ExpectRoundLines(Stroke(FPen(color, 20).Cap(EPenCap::Round), point), { point }, 20, "solid");
			ExpectRoundLines(Stroke(FPen::Dashed(color, 20).Cap(EPenCap::Round), point), { point }, 20, "dashed");
			ExpectRoundLines(Stroke(FPen::Dotted(color, 20).Cap(EPenCap::Round), point), { point }, 20, "dotted");
			EXPECT_TRUE(Stroke(FPen(color, 20), point).CoversAt(FVec2(50.1f, 50.2f)).empty()) << "flat";
		}
	}

	TEST_F(PenCapTest, LastPointTwiceKeepsTheEndRound)
	{
		const FLine line = { { 30, 50 }, { 30, 50 }, { 70, 50 }, { 70, 50 } };
		ExpectRoundLines(Stroke(FPen(color, 20).Cap(EPenCap::Round), line), { line }, 20, "repeated points");
	}

	// Pens keep their thickness in a transform, so the ends stay round as well.
	TEST_F(PenCapTest, StaysRoundInATransform)
	{
		box->Transform = FAffineTransform::Scale(FVec2(2, 0.5f));
		ExpectRoundLines(Stroke(FPen(color, 20).Cap(EPenCap::Round), { { 15, 60 }, { 35, 120 } }), { { { 30, 30 }, { 70, 60 } } }, 20, "stretched");
	}

	TEST_F(PenCapTest, ShowsInAClipThatTheLineItselfIsOutsideOf)
	{
		box->Clip = FRect(FVec2(50, 0), FVec2(100, 100));
		const FFrameReader frame = Stroke(FPen(color, 20).Cap(EPenCap::Round), { { 20, 50 }, { 45, 50 } });

		EXPECT_EQ(frame.CoversAt(FVec2(52, 51)).size(), 1u);
	}

	TEST_F(PenCapTest, ContinuesTheGradient)
	{
		const FGradient gradient = FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1);
		for (EGradientSpace space : { EGradientSpace::ArcLength, EGradientSpace::WorldSpace })
		{
			const FFrameReader frame = Stroke(FPen::Gradient(gradient, 20).GradientSpace(space).Cap(EPenCap::Round), { { 30, 50 }, { 70, 50 } });

			for (f32 y : { 44.3f, 50.2f, 55.7f })
			{
				const std::vector<FCover> start = frame.CoversAt(FVec2(26, y)), end = frame.CoversAt(FVec2(74, y));
				ASSERT_EQ(start.size(), 1u);
				ASSERT_EQ(end.size(), 1u);
				// The shader keeps anything below 0 or above 1 at the end colors.
				EXPECT_LE(start[0].UV.x, 0.001f) << "space " << (int)space << ", y " << y;
				EXPECT_GE(end[0].UV.x, 0.999f) << "space " << (int)space << ", y " << y;
			}
		}
	}

	TEST_F(PenCapTest, IsComparedAndAnimated)
	{
		const FPen flat(FColors::Red, 2), round = FPen(FColors::Red, 2).Cap(EPenCap::Round);
		EXPECT_NE(flat, round);

		FPen gradient = FPen::Gradient(FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1), 4).Cap(EPenCap::Round);
		for (const FPen& from : { round, gradient })
			for (const FPen& to : { round, gradient })
				for (f32 t : { 0.0f, 0.3f, 0.7f, 1.0f })
					EXPECT_EQ(FAnimatable<FPen>::Lerp(from, to, t).GetCap(), EPenCap::Round) << t;

		EXPECT_EQ(FAnimatable<FPen>::Lerp(flat, round, 0.3f).GetCap(), EPenCap::Flat);
		EXPECT_EQ(FAnimatable<FPen>::Lerp(flat, round, 0.7f).GetCap(), EPenCap::Round);
	}

	class FlatEndTest : public PenCapTest
	{
	protected:

		//! @brief The alpha at a point, or 0 if nothing is drawn there. Fails if something is drawn twice.
		static f32 AlphaAt(const FFrameReader& frame, FVec2 point)
		{
			const std::vector<FCover> covers = frame.CoversAt(point);
			EXPECT_LE(covers.size(), 1u) << "at (" << point.x << ", " << point.y << ")";
			return covers.empty() ? 0.0f : covers[0].Color.w;
		}

		//! @brief How much of the line there is along y = 50.1, which is its length if nothing gets lost.
		static f32 LengthDrawn(const FFrameReader& frame)
		{
			f32 sum = 0;
			for (f32 x = 5.013f; x < 95; x += 0.05f)
				for (const FCover& cover : frame.CoversAt(FVec2(x, 50.1f)))
					sum += cover.Color.w * 0.05f;
			return sum;
		}
	};

	TEST_F(FlatEndTest, FadesOverOnePixel)
	{
		for (int degrees = 0; degrees < 360; degrees += 35)
		{
			const f32 angle = (f32)degrees * FMath::PI / 180.0f;
			const FVec2 along(std::cos(angle), std::sin(angle)), side(-along.y, along.x), start(50, 50), end = start + along * 30;
			const FFrameReader frame = Stroke(FPen(FColors::White, 20), { start, end });

			for (f32 across : { -7.3f, 0.2f, 6.1f })
			{
				for (f32 beyond : { -0.7f, -0.3f, 0.0f, 0.3f, 0.7f })
				{
					const f32 expected = std::clamp(0.5f - beyond, 0.0f, 1.0f);
					EXPECT_NEAR(AlphaAt(frame, end + along * beyond + side * across), expected, 0.01f) << degrees << " degrees, " << beyond << " beyond the end";
					EXPECT_NEAR(AlphaAt(frame, start - along * beyond + side * across), expected, 0.01f) << degrees << " degrees, " << beyond << " before the start";
				}
			}
		}
	}

	TEST_F(FlatEndTest, StaysSharpOnAPixelEdge)
	{
		const FFrameReader frame = Stroke(FPen(FColors::White, 20), { { 30, 50 }, { 70, 50 } });

		// The centers of the pixels on both sides of each end.
		EXPECT_NEAR(AlphaAt(frame, FVec2(69.499f, 51)), 1, 0.01f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(70.501f, 51)), 0, 0.01f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(30.501f, 51)), 1, 0.01f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(29.499f, 51)), 0, 0.01f);
	}

	TEST_F(FlatEndTest, ThinLine)
	{
		const FFrameReader frame = Stroke(FPen(FColors::White, 1), { { 30, 50 }, { 70, 50 } });

		EXPECT_NEAR(AlphaAt(frame, FVec2(69, 50.01f)), 1, 0.02f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(70.2f, 50.01f)), 0.3f, 0.02f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(29.8f, 50.01f)), 0.3f, 0.02f);
	}

	TEST_F(FlatEndTest, IsHardWithoutAntiAliasing)
	{
		box->AntiAliased = false;
		const FFrameReader frame = Stroke(FPen(FColors::White, 20), { { 30, 50 }, { 70, 50 } });

		EXPECT_EQ(AlphaAt(frame, FVec2(69.9f, 51)), 1);
		EXPECT_EQ(AlphaAt(frame, FVec2(70.1f, 51)), 0);
	}

	TEST_F(FlatEndTest, EveryDashFades)
	{
		const FFrameReader frame = Stroke(FPen::Dashed(FColors::White, 7, 3, 3), { { 20, 50 }, { 80, 50 } });

		for (f32 x = 20; x < 80; x += 6)
		{
			EXPECT_NEAR(AlphaAt(frame, FVec2(x - 0.25f, 50.1f)), 0.25f, 0.01f) << x;
			EXPECT_NEAR(AlphaAt(frame, FVec2(x + 0.25f, 50.1f)), 0.75f, 0.01f) << x;
			EXPECT_NEAR(AlphaAt(frame, FVec2(x + 1.4f, 50.1f)), 1, 0.01f) << x;
			EXPECT_NEAR(AlphaAt(frame, FVec2(x + 3.25f, 50.1f)), 0.25f, 0.01f) << x;
			EXPECT_NEAR(AlphaAt(frame, FVec2(x + 4.5f, 50.1f)), 0, 0.01f) << x;
		}
	}

	// Too short for a fade at both ends, so it gets fainter instead.
	TEST_F(FlatEndTest, KeepsItsLength)
	{
		for (f32 length : { 0.1f, 0.4f, 0.9f, 1.0f, 1.03f, 1.5f, 3.0f, 20.0f })
			EXPECT_NEAR(LengthDrawn(Stroke(FPen(FColors::White, 20), { { 50, 50 }, { 50 + length, 50 } })), length, 0.06f) << length;
	}

	// The fade can be longer than the last part of the line.
	TEST_F(FlatEndTest, ManyPointsNearTheEnd)
	{
		FLine line;
		for (int i = 0; i <= 100; i++)
			line.push_back(FVec2(50 + (f32)i * 0.05f, 50));
		line.push_back(line.back());
		const FFrameReader frame = Stroke(FPen(FColors::White, 20), line);

		EXPECT_NEAR(AlphaAt(frame, FVec2(55.25f, 51)), 0.25f, 0.02f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(54.75f, 51)), 0.75f, 0.02f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(49.75f, 51)), 0.25f, 0.02f);
		EXPECT_NEAR(LengthDrawn(frame), 5, 0.06f);
	}

	// The first dash starts halfway, and the last one goes on into it.
	TEST_F(FlatEndTest, DashWhereAnOutlineStartsIsWhole)
	{
		box->IsClosed = true;
		const FFrameReader frame = Stroke(FPen::Dashed(FColors::White, 8, 10, 10).DashPhase(5), { { 50, 20 }, { 80, 20 }, { 80, 80 }, { 20, 80 }, { 20, 20 } });

		for (f32 x : { 49.3f, 49.8f, 50.2f, 50.7f })
			EXPECT_NEAR(AlphaAt(frame, FVec2(x, 20.1f)), 1, 0.01f) << x;
		EXPECT_NEAR(AlphaAt(frame, FVec2(55.25f, 20.1f)), 0.25f, 0.01f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(44.75f, 20.1f)), 0.25f, 0.01f);
	}

	TEST_F(FlatEndTest, FullRingHasNoSeam)
	{
		FLine ring;
		for (int i = 0; i <= 90; i++)
		{
			const f32 angle = FMath::PI * 2.0f * (f32)i / 90.0f;
			ring.push_back(FVec2(50, 50) + FVec2(std::cos(angle), std::sin(angle)) * 30);
		}
		const FFrameReader frame = Stroke(FPen(FColors::White, 20), ring);

		for (f32 x = 71.5f; x < 89; x += 0.7f)
			for (f32 y : { 49.3f, 49.7f, 49.9f, 50.1f, 50.3f, 50.7f })
				EXPECT_NEAR(AlphaAt(frame, FVec2(x, y)), 1, 0.01f) << "at (" << x << ", " << y << ")";
	}

	class FilledBox : public TestBox
	{
		FUSION_CLASS(FilledBox, TestBox)
	public:

		FBrush Brush;

		void Paint(FPainter& painter) override
		{
			painter.SetBrush(Brush);
			painter.FillRect(FRect::FromSize(FVec2(10, 10), FVec2(80, 40)));
		}
	};

	class GradientBrushTest : public FWidgetTest
	{
	protected:

		//! @brief Fills an 80 x 40 box and returns what the shader gets.
		FUIDrawItem SentToShader(FGradient gradient)
		{
			Ref<FilledBox> box = NewObject<FilledBox>(nullptr);
			box->Size = FVec2(100, 100);
			box->Brush = gradient.AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1);
			Show(box);

			const IPtr<FRenderSnapshot> frame = LastFrame();
			for (SizeT i = 0; i < frame->drawItemArray.Size(); i++)
				if (frame->drawItemArray[i].gradientStopCount == 2)
					return frame->drawItemArray[i];

			ADD_FAILURE() << "no gradient was drawn";
			return {};
		}
	};

	TEST_F(GradientBrushTest, RadialSendsCenterAndRadius)
	{
		const FUIDrawItem item = SentToShader(FGradient::Radial(FVec2(0.25f, 0.75f), 0.4f));

		EXPECT_EQ(item.shaderType, EUIShaderType::RadialGradient);
		EXPECT_FLOAT_EQ(item.gradientCenter.x, 0.25f);
		EXPECT_FLOAT_EQ(item.gradientCenter.y, 0.75f);
		EXPECT_FLOAT_EQ(item.gradientRadius, 0.4f);
	}

	// Without the size, the angles would be stretched on a box that isn't square.
	TEST_F(GradientBrushTest, ConicalSendsAngleCenterAndSize)
	{
		const FUIDrawItem item = SentToShader(FGradient::Conical(FVec2(0.25f, 0.75f), 1.5f));

		EXPECT_EQ(item.shaderType, EUIShaderType::ConicGradient);
		EXPECT_FLOAT_EQ(item.gradientAngle, 1.5f);
		EXPECT_FLOAT_EQ(item.gradientCenter.x, 0.25f);
		EXPECT_FLOAT_EQ(item.gradientCenter.y, 0.75f);
		EXPECT_FLOAT_EQ(item.gradientRectSize.x, 80);
		EXPECT_FLOAT_EQ(item.gradientRectSize.y, 40);
	}

	TEST(GradientTest, GlowFadesSmoothlyToTransparent)
	{
		const FGradient glow = FGradient::Glow(FColor(1, 0.5f, 0, 0.8f), FVec2(0.2f, 0.3f), 0.4f);
		const auto& stops = glow.GetStops();

		EXPECT_TRUE(glow.IsRadial());
		EXPECT_EQ(glow.GetCenter(), FVec2(0.2f, 0.3f));
		EXPECT_FLOAT_EQ(glow.GetRadius(), 0.4f);

		ASSERT_GE(stops.Size(), 4);
		EXPECT_FLOAT_EQ(stops[0].Position, 0);
		EXPECT_FLOAT_EQ(stops[0].Color.a, 0.8f); // keeps the color's own alpha
		EXPECT_FLOAT_EQ(stops.Last().Position, 1);
		EXPECT_NEAR(stops.Last().Color.a, 0, 0.0001f);

		// Only the alpha fades. A transparent black at the end would make the edge dirty.
		EXPECT_EQ(stops.Last().Color.WithAlpha(1), FColor(1, 0.5f, 0));

		for (SizeT i = 1; i < stops.Size(); ++i)
			EXPECT_LT(stops[i].Color.a, stops[i - 1].Color.a);

		// An even fade would lose the same amount at every stop.
		const f32 firstDrop = stops[0].Color.a - stops[1].Color.a;
		const f32 middleDrop = stops[stops.Size() / 2 - 1].Color.a - stops[stops.Size() / 2].Color.a;
		EXPECT_LT(firstDrop, middleDrop * 0.5f);
	}

	class FilledLines : public TestBox
	{
		FUSION_CLASS(FilledLines, TestBox)
	public:

		FBrush Brush;
		TArray<FVec2> A, B;	// without B, fills down or up to the baseline
		f32 Baseline = 0;
		bool AntiAliased = true;
		FAffineTransform Transform = FAffineTransform::Identity();

		void Paint(FPainter& painter) override
		{
			painter.SetBrush(Brush);
			painter.SetAntiAliasing(AntiAliased);
			painter.PushTransform(Transform);
			if (B.IsEmpty())
				painter.FillBetween(A, Baseline);
			else
				painter.FillBetween(A, B);
			painter.PopTransform();
		}
	};

	class FillBetweenTest : public FWidgetTest
	{
	protected:

		using FLine = TArray<FVec2>;

		Ref<FilledLines> box = NewObject<FilledLines>(nullptr);

		void SetUp() override
		{
			FWidgetTest::SetUp();
			box->Size = FVec2(100, 100);
			box->Brush = FColor(1, 1, 1, 0.5f);
		}

		FFrameReader Fill(FLine a, FLine b, f32 baseline = 0)
		{
			box->A = std::move(a);
			box->B = std::move(b);
			box->Baseline = baseline;
			Show(box);
			return FFrameReader(LastFrame());
		}

		FFrameReader Fill(FLine line, f32 baseline) { return Fill(std::move(line), {}, baseline); }

		static f32 AlphaAt(const FFrameReader& frame, FVec2 point)
		{
			f32 alpha = 0;
			for (const FCover& cover : frame.CoversAt(point))
				alpha += cover.Color.w;
			return alpha;
		}

		static f32 HeightAt(const FLine& line, f32 x)
		{
			for (SizeT i = 1; i < line.Size(); i++)
				if (x <= line[i].x && line[i].x > line[i - 1].x)
					return line[i - 1].y + (line[i].y - line[i - 1].y) * (x - line[i - 1].x) / (line[i].x - line[i - 1].x);
			return line.Last().y;
		}

		//! @brief Every point between the lines has to be drawn exactly once, and every other point not at all.
		void ExpectFilledOnce(const FLine& a, const FLine& b, const std::string& what)
		{
			const FFrameReader frame(LastFrame());
			const FAffineTransform toLocal = box->Transform.Inverse();
			int wrong = 0, filled = 0;

			for (f32 y = 1.137f; y < 100; y += 0.917f)
			{
				for (f32 x = 1.093f; x < 100; x += 0.917f)
				{
					// The soft edges are only a pixel wide, so a point counts if everything around it agrees.
					int inside = 0;
					for (int i = 0; i < 32; i++)
					{
						const f32 angle = FMath::PI * (f32)i / 16.0f;
						const FVec2 near = toLocal.TransformPoint(FVec2(x, y) + FVec2(std::cos(angle), std::sin(angle)) * 1.2f);
						const f32 yA = HeightAt(a, near.x), yB = HeightAt(b, near.x);
						inside += near.x > a[0].x && near.x < a.Last().x && near.y > std::min(yA, yB) && near.y < std::max(yA, yB);
					}
					if (inside != 0 && inside != 32)
						continue;

					const std::vector<FCover> covers = frame.CoversAt(FVec2(x, y));
					const bool isRight = inside == 0 ? covers.empty() : covers.size() == 1 && std::abs(covers[0].Color.w - 0.5f) < 0.01f;
					filled += inside == 32;
					if (!isRight && wrong++ == 0)
						ADD_FAILURE() << what << ": drawn " << covers.size() << " times at (" << x << ", " << y << "), " << (inside ? "inside" : "outside");
				}
			}
			EXPECT_EQ(wrong, 0) << what;
			EXPECT_GT(filled, 100) << what;
		}
	};

	TEST_F(FillBetweenTest, FillsToTheBaselineOnEitherSide)
	{
		const FLine line = { { 10, 60 }, { 30, 30 }, { 45, 55 }, { 70, 20 }, { 90, 45 } };

		for (f32 baseline : { 90.0f, 5.0f, 42.0f }) // below, above and through the middle
		{
			Fill(line, baseline);
			ExpectFilledOnce(line, { { 10, baseline }, { 90, baseline } }, "baseline at " + std::to_string(baseline));
		}
	}

	TEST_F(FillBetweenTest, FillsBetweenTwoLines)
	{
		const FLine a = { { 10, 30 }, { 40, 15 }, { 65, 40 }, { 90, 20 } };
		const FLine apart = { { 10, 70 }, { 40, 60 }, { 65, 85 }, { 90, 50 } };
		const FLine crossing = { { 10, 70 }, { 40, 5 }, { 65, 85 }, { 90, 2 } };

		Fill(a, apart);
		ExpectFilledOnce(a, apart, "apart");
		Fill(apart, a);
		ExpectFilledOnce(apart, a, "swapped");
		Fill(a, crossing);
		ExpectFilledOnce(a, crossing, "crossing");
	}

	TEST_F(FillBetweenTest, CrossesAtAPoint)
	{
		const FLine a = { { 10, 20 }, { 50, 50 }, { 90, 80 } }, b = { { 10, 80 }, { 50, 50 }, { 90, 20 } };

		Fill(a, b);
		ExpectFilledOnce(a, b, "crossing at a point");
	}

	TEST_F(FillBetweenTest, JumpsStraightUpAndDown)
	{
		const FLine line = { { 10, 70 }, { 40, 70 }, { 40, 20 }, { 65, 20 }, { 65, 50 }, { 90, 50 } };

		Fill(line, 90);
		ExpectFilledOnce(line, { { 10, 90 }, { 90, 90 } }, "steps");

		// The sides of a step are as soft as everything else, and a jump from the baseline is as sharp.
		const FFrameReader frame = Fill({ { 10, 90 }, { 50, 90 }, { 50, 20 }, { 90, 20 } }, 90);
		for (f32 y : { 30.1f, 55.1f, 80.1f })
		{
			EXPECT_NEAR(AlphaAt(frame, FVec2(49.4f, y)), 0, 0.01f) << y;
			EXPECT_NEAR(AlphaAt(frame, FVec2(50, y)), 0.25f, 0.02f) << y;
			EXPECT_NEAR(AlphaAt(frame, FVec2(50.6f, y)), 0.5f, 0.01f) << y;
		}
	}

	TEST_F(FillBetweenTest, WorksInATransform)
	{
		const FLine line = { { -40, 10 }, { -10, -30 }, { 15, 20 }, { 40, -20 } };

		for (f32 degrees : { 0.0f, 30.0f, 90.0f, 200.0f })
		{
			for (f32 flip : { 1.0f, -1.0f })
			{
				box->Transform = FAffineTransform::Translation(FVec2(50, 50)) * FAffineTransform::Rotation(FMath::Deg2Rad(degrees)) * FAffineTransform::Scale(FVec2(flip, 1));
				Fill(line, 0.0f);
				ExpectFilledOnce(line, { { -40, 0 }, { 40, 0 } }, std::to_string(degrees) + " degrees, flip " + std::to_string(flip));
			}
		}
	}

	TEST_F(FillBetweenTest, EdgesFadeOverOnePixel)
	{
		const FFrameReader frame = Fill({ { 10, 30 }, { 90, 30 } }, 70);

		for (f32 beyond : { -0.6f, -0.3f, 0.0f, 0.3f, 0.6f })
		{
			const f32 expected = std::clamp(0.5f - beyond, 0.0f, 1.0f) * 0.5f;
			for (FVec2 point : { FVec2(48.3f, 30 - beyond), FVec2(48.3f, 70 + beyond), FVec2(10 - beyond, 48.3f), FVec2(90 + beyond, 48.3f) })
				EXPECT_NEAR(AlphaAt(frame, point), expected, 0.01f) << "at (" << point.x << ", " << point.y << ")";
		}

		box->AntiAliased = false;
		const FFrameReader hard = Fill({ { 10, 30 }, { 90, 30 } }, 70);
		EXPECT_NEAR(AlphaAt(hard, FVec2(48.3f, 30.01f)), 0.5f, 0.01f);
		EXPECT_EQ(AlphaAt(hard, FVec2(48.3f, 29.99f)), 0);
	}

	// Or a value of 0 would draw a faint line along the baseline.
	TEST_F(FillBetweenTest, NothingBetweenLinesThatTouch)
	{
		const FFrameReader frame = Fill({ { 10, 70 }, { 50, 70 }, { 60, 30 }, { 90, 30 } }, 70);

		for (f32 y = 68.05f; y < 72; y += 0.1f)
			EXPECT_LT(AlphaAt(frame, FVec2(30.3f, y)), 0.01f) << y;
		EXPECT_NEAR(AlphaAt(frame, FVec2(75, 50)), 0.5f, 0.01f);
	}

	TEST_F(FillBetweenTest, ThinnerThanAPixelIsFainter)
	{
		for (f32 thickness : { 0.25f, 0.5f, 1.0f, 2.0f })
		{
			const FFrameReader frame = Fill({ { 10, 50 }, { 90, 50 } }, 50 + thickness);

			f32 drawn = 0;
			for (f32 y = 45.005f; y < 60; y += 0.01f)
				drawn += AlphaAt(frame, FVec2(48.3f, y)) * 0.01f;

			EXPECT_GT(drawn, 0) << thickness;
			EXPECT_LE(drawn, thickness * 0.5f + 0.01f) << thickness;
			if (thickness >= 1)
			{
				EXPECT_NEAR(drawn, thickness * 0.5f, 0.01f) << thickness;
			}
		}
	}

	// Rising from the baseline over a long way, only the first pixel of height may be fainter.
	TEST_F(FillBetweenTest, StaysSolidNextToACrossing)
	{
		const FFrameReader frame = Fill({ { 10, 80 }, { 90, 20 } }, 50);

		EXPECT_NEAR(AlphaAt(frame, FVec2(46, 51.5f)), 0.5f, 0.01f);
		EXPECT_NEAR(AlphaAt(frame, FVec2(54, 48.5f)), 0.5f, 0.01f);
	}

	TEST_F(FillBetweenTest, GradientCoversTheWholeArea)
	{
		box->Brush = FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1);
		const FFrameReader frame = Fill({ { 10, 40 }, { 50, 20 }, { 90, 40 } }, 60);

		const std::vector<FCover> covers = frame.CoversAt(FVec2(30, 50));
		ASSERT_EQ(covers.size(), 1u);
		EXPECT_EQ(covers[0].Shader, EUIShaderType::LinearGradient);
		EXPECT_NEAR(covers[0].UV.x, 0.25f, 0.02f);
		EXPECT_NEAR(covers[0].UV.y, 0.75f, 0.02f);
	}

	TEST_F(FillBetweenTest, DrawsNothingWithoutAnArea)
	{
		for (const FLine& line : { FLine{}, FLine{ { 10, 50 } }, FLine{ { 10, 70 }, { 90, 70 } }, FLine{ { 50, 10 }, { 50, 90 } } })
		{
			Fill(line, 70);
			EXPECT_EQ(LastFrame()->vertexArray.Size(), 0) << line.Size() << " points";
		}
	}

#ifndef NDEBUG
	TEST_F(FillBetweenTest, WarnsAboutWrongPoints)
	{
		// Kept between repeats of this test, because the library only warns once per run.
		static int warnings = 0;

		Fill({ { 10, 50 }, { 60, 30 }, { 40, 20 } }, 70);
		Tick(5);
		warnings += FTestApp::WarningCount();
		EXPECT_EQ(warnings, 1);
	}
#endif
}
