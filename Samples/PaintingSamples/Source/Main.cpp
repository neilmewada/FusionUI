#include <Fusion/Core.h>
#include <Fusion/Widgets.h>

#include <chrono>
#include <ctime>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

using namespace Fusion;

//! @brief Base of every drawing in this sample: colors from the theme, and helpers to lay out examples side by side.
class PaintDemo : public FWidget
{
	FUSION_WIDGET(PaintDemo, FWidget)
public:

	PaintDemo()
	{
		// Styles are found by exact class name, so the derived demos have to ask for this one.
		Style("PaintDemo");
	}

	FUSION_STYLE_PROPERTIES(
		(FColor, TextColor, Paint),
		(FColor, LineColor, Paint),
		(FColor, FillColor, Paint)
	);

protected:

	static constexpr f32 kCaptionHeight = 18.0f;

	//! @brief One of several equally wide cells, without the caption under it.
	FRect GetCell(int index, int count) const
	{
		const FVec2 size = GetLayoutSize();
		const f32 width = size.x / (f32)count;

		return FRect::FromSize((f32)index * width, 0, width, size.y - kCaptionHeight);
	}

	static FRect CenterInCell(const FRect& cell, FVec2 size)
	{
		return FRect::FromSize(cell.GetCenter() - size * 0.5f, size);
	}

	void DrawCaption(FPainter& painter, const FRect& cell, const FString& text) const
	{
		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 11));
		painter.SetPen(TextColor());
		painter.DrawText(FRect(cell.left, cell.bottom, cell.right, cell.bottom + kCaptionHeight), text,
			ETextWrap::None, EHAlign::Center, EVAlign::Center);
	}
};

//! @brief A drawing that plays while the mouse is over it, or all the time.
class AnimatedPaintDemo : public PaintDemo
{
	FUSION_WIDGET(AnimatedPaintDemo, PaintDemo)
public:

	AnimatedPaintDemo()
	{
		m_Phase = 0.0f;
		m_Duration = 4.0f;
		m_AlwaysPlays = false;
	}

	//! @brief Goes from 0 to 1, then starts over.
	FUSION_PROPERTY(f32, Phase);

	FUSION_PROPERTY(f32, Duration);
	FUSION_PROPERTY(bool, AlwaysPlays);

	// Animations need the application, which a widget only has once it is in a window.
	void SetParentSurfaceRecursive(Ref<FSurface> surface) override
	{
		Super::SetParentSurfaceRecursive(surface);

		if (surface && AlwaysPlays())
			Play();
	}

	void OnMouseEnter(FMouseEvent& event) override
	{
		Super::OnMouseEnter(event);

		if (!AlwaysPlays())
			Play();
	}

	void OnMouseLeave(FMouseEvent& event) override
	{
		Super::OnMouseLeave(event);

		if (!AlwaysPlays() && animation)
			animation->Pause();
	}

protected:

	//! @brief Goes smoothly from 0 to 1 and back once per loop. `shift` moves where in that it starts.
	f32 GetWave(f32 shift = 0.0f) const
	{
		return 0.5f - 0.5f * FMath::Cos((Phase() + shift) * FMath::PI * 2.0f);
	}

private:

	void Play()
	{
		if (animation)
		{
			animation->Resume();
			return;
		}

		animation = FAnimate_Tween(this, Phase)
			.Duration(Duration())
			.Loop(EAnimationLoopMode::Loop)
			.Easing(EEasingType::Linear)
			.From(0.0f)
			.To(1.0f)
			.Play();
	}

	Ref<FAnimation> animation;
};

//! @brief Kept free for curve drawing, such as filling the area under a curve.
class CurvesDemo : public PaintDemo
{
	FUSION_WIDGET(CurvesDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FRect area = FRect::FromSize(FVec2(1, 1), GetLayoutSize() - FVec2(2, 2));

		// Placeholder: replace everything below.
		painter.SetPen(FPen::Dashed(TextColor(), 1.0f, 6.0f, 6.0f));
		painter.StrokeRect(area, FVec4(1, 1, 1, 1) * 4.0f);

		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 13));
		painter.SetPen(TextColor());
		painter.DrawText(area, "Curve drawing goes here: CurvesDemo::Paint()", ETextWrap::None, EHAlign::Center, EVAlign::Center);
	}
};

class WavesDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(WavesDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		// Speed is in whole waves per loop, so that the end of the loop fits its start.
		struct FWave { f32 Count; f32 Speed; f32 Height; f32 Thickness; f32 Opacity; };

		const FWave waves[] = {
			{ 3.5f, 3.0f, 0.45f, 1.5f, 0.35f },
			{ 2.5f, 2.0f, 0.65f, 2.0f, 0.6f },
			{ 1.5f, 1.0f, 0.9f,  3.0f, 1.0f }
		};

		const FVec2 size = GetLayoutSize();
		constexpr int pointCount = 120;

		for (const FWave& wave : waves)
		{
			painter.PathClear();
			for (int i = 0; i <= pointCount; i++)
			{
				const f32 x = (f32)i / (f32)pointCount;
				const f32 flatEnds = FMath::Sin(x * FMath::PI);
				const f32 y = FMath::Sin((x * wave.Count - Phase() * wave.Speed) * FMath::PI * 2.0f) * flatEnds * wave.Height;

				painter.PathInsert(FVec2(x, 0.5f + y * 0.5f) * size);
			}

			FColor left = FColor::RGBHex(0x199EC7);
			FColor middle = FColor::RGBHex(0x7C5CE6);
			FColor right = FColor::RGBHex(0xF06A8C);
			left.a = middle.a = right.a = wave.Opacity;

			painter.SetPen(FPen::Gradient(
				FGradient::Linear().AddStop(left, 0.0f).AddStop(middle, 0.5f).AddStop(right, 1.0f),
				wave.Thickness
			).Cap(EPenCap::Round));
			painter.PathStroke(false);
		}
	}
};

class ProgressRingsDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(ProgressRingsDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FColor start = FColor::RGBHex(0x7C5CE6);
		const FColor end = FColor::RGBHex(0xF06A8C);

		DrawRing(painter, GetCell(0, 3), "Gradient", GetWave(0.35f),
			FPen::Gradient(FGradient::Linear().AddStop(start, 0.0f).AddStop(end, 1.0f), kThickness).Cap(EPenCap::Round));

		DrawRing(painter, GetCell(1, 3), "Solid", GetWave(0.2f), FPen(FillColor(), kThickness).Cap(EPenCap::Round));

		DrawRing(painter, GetCell(2, 3), "Dashed", GetWave(0.5f), FPen::Dashed(LineColor(), kThickness, 3.0f, 3.0f));
	}

private:

	static constexpr f32 kRadius = 38.0f;
	static constexpr f32 kThickness = 7.0f;

	void DrawRing(FPainter& painter, const FRect& cell, const FString& name, f32 progress, const FPen& pen) const
	{
		const FVec2 center = cell.GetCenter();

		FColor trackColor = TextColor();
		trackColor.a = 0.15f;
		painter.SetPen(FPen(trackColor, kThickness));
		painter.StrokeCircle(center, kRadius);

		if (progress > 0.01f)
		{
			const f32 startAngle = -FMath::PI * 0.5f;
			const f32 endAngle = startAngle + progress * FMath::PI * 2.0f;

			painter.PathClear();
			painter.PathArcTo(center, kRadius, startAngle, endAngle);
			painter.SetPen(pen);
			painter.PathStroke(false);
		}

		painter.SetFont(FFont::Bold(FFont::kDefaultFamilyName, 16));
		painter.SetPen(LineColor());
		painter.DrawText(cell, FString::Format("{}%", FMath::RoundToInt(progress * 100.0f)), ETextWrap::None, EHAlign::Center, EVAlign::Center);

		DrawCaption(painter, cell, name);
	}
};

class CircleRevealDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(CircleRevealDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FRect area = FRect(FVec2(), GetLayoutSize());
		const FVec4 corners = FVec4(1, 1, 1, 1) * 8.0f;
		const FString text = "Circle reveal";

		FColor hiddenColor = TextColor();
		hiddenColor.a = 0.1f;
		painter.SetBrush(hiddenColor);
		painter.FillRect(area, corners);

		painter.SetFont(FFont::Bold(FFont::kDefaultFamilyName, 34));
		painter.SetPen(TextColor());
		painter.DrawText(area, text, ETextWrap::None, EHAlign::Center, EVAlign::Center);

		// Half the diagonal is enough to reach the corners. Starts partly open, so there is something to see before it plays.
		const f32 radius = GetWave(0.2f) * FVec2::Distance(FVec2(), area.GetSize()) * 0.5f;
		if (radius < 1.0f)
			return;

		painter.PushClip(FRect::FromSize(area.GetCenter() - FVec2(radius, radius), FVec2(radius, radius) * 2.0f), FCircle());

		painter.SetBrush(
			FGradient::Linear()
			.AddStop(FColor::RGBHex(0x199EC7), 0.0f)
			.AddStop(FColor::RGBHex(0x7C5CE6), 0.5f)
			.AddStop(FColor::RGBHex(0xF06A8C), 1.0f)
		);
		painter.FillRect(area, corners);

		painter.SetPen(FColors::White);
		painter.DrawText(area, text, ETextWrap::None, EHAlign::Center, EVAlign::Center);

		painter.PopClip();
	}
};

class SpinnersDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(SpinnersDemo, AnimatedPaintDemo)
public:

	// Everything turns or pulses a whole number of times per loop, so that the end of the loop fits its start.
	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		constexpr f32 radius = 24.0f;
		constexpr f32 fullTurn = FMath::PI * 2.0f;

		const FRect arcCell = GetCell(0, 3);
		const f32 arcStart = Phase() * 4.0f * fullTurn;
		const f32 arcLength = FMath::Lerp(0.15f, 0.7f, GetWave()) * fullTurn;
		painter.PathClear();
		painter.PathArcTo(arcCell.GetCenter(), radius, arcStart, arcStart + arcLength);
		painter.SetPen(FPen(FillColor(), 5.0f).Cap(EPenCap::Round));
		painter.PathStroke(false);
		DrawCaption(painter, arcCell, "Arc");

		const FRect dotsCell = GetCell(1, 3);
		for (int i = 0; i < 3; i++)
		{
			// Each dot is a bit behind the one before it.
			const f32 pulse = 0.5f + 0.5f * FMath::Sin((Phase() * 4.0f - (f32)i * 0.15f) * fullTurn);

			FColor color = FillColor();
			color.a = FMath::Lerp(0.3f, 1.0f, pulse);
			painter.SetBrush(color);
			painter.FillCircle(dotsCell.GetCenter() + FVec2((f32)(i - 1) * 22.0f, 0), FMath::Lerp(4.0f, 8.0f, pulse));
		}
		DrawCaption(painter, dotsCell, "Dots");

		const FRect dashesCell = GetCell(2, 3);
		const f32 dashPeriod = fullTurn * radius / 10.0f;
		painter.SetPen(FPen::Dashed(FillColor(), 5.0f, dashPeriod * 0.5f, dashPeriod * 0.5f).DashPhase((1.0f - Phase()) * dashPeriod * 10.0f));
		painter.StrokeCircle(dashesCell.GetCenter(), radius);
		DrawCaption(painter, dashesCell, "Dashes");
	}
};

class ShapeMorphDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(ShapeMorphDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FColor yellow = FColor::RGBHex(0xFFC742);
		const FColor pink = FColor::RGBHex(0xF06A8C);
		const FColor purple = FColor::RGBHex(0x7C5CE6);

		// Each one starts at a different shape.
		const FRect solidCell = GetCell(0, 3);
		AddShapePath(painter, solidCell.GetCenter(), 0.0f);
		painter.SetBrush(FillColor());
		painter.SetPen(FPen(LineColor(), 2.0f));
		painter.PathFillAndStroke();
		DrawCaption(painter, solidCell, "Solid");

		const FRect outlineCell = GetCell(1, 3);
		AddShapePath(painter, outlineCell.GetCenter(), 1.0f);
		painter.SetPen(FPen::Gradient(FGradient::Linear().AddStop(yellow, 0.0f).AddStop(pink, 0.33f).AddStop(purple, 0.66f).AddStop(yellow, 1.0f), 4.0f));
		painter.PathStroke(true);
		DrawCaption(painter, outlineCell, "Outline");

		const FRect conicalCell = GetCell(2, 3);
		const FVec2 gradientCenter = AddShapePath(painter, conicalCell.GetCenter(), 2.0f);
		painter.SetBrush(FGradient::Conical(gradientCenter, 0.0f).AddStop(yellow, 0.0f).AddStop(pink, 0.33f).AddStop(purple, 0.66f).AddStop(yellow, 1.0f));
		painter.PathFill();
		DrawCaption(painter, conicalCell, "Conical");
	}

private:

	//! @brief How far from the center the side of a regular shape is, as 1 / distance. Its corners are at a distance of 1.
	static f32 GetInverseDistance(f32 angle, int corners)
	{
		if (corners == 0)
			return 1.0f; // circle

		const f32 halfSide = FMath::PI / (f32)corners;
		return FMath::Cos(std::fmod(angle, halfSide * 2.0f) - halfSide) / FMath::Cos(halfSide);
	}

	//! @brief Adds a shape between a triangle, a hexagon and a circle. Returns where its center is in its bounds, from 0 to 1.
	FVec2 AddShapePath(FPainter& painter, const FVec2& center, f32 startShape) const
	{
		constexpr int corners[] = { 3, 6, 0 };
		constexpr int pointCount = 120; // has to fit all corners exactly, or they get cut off
		constexpr f32 radius = 36.0f;

		const f32 position = startShape + Phase() * 3.0f;
		const int shape = FMath::FloorToInt(position);

		// Stays on each shape for a moment.
		const f32 moving = FMath::Clamp01((position - (f32)shape) * 2.0f - 0.5f);
		const f32 blend = moving * moving * (3.0f - 2.0f * moving);

		FVec2 min, max;

		painter.PathClear();
		for (int i = 0; i < pointCount; i++)
		{
			const f32 angle = (f32)i / (f32)pointCount * FMath::PI * 2.0f;

			// PathFill() needs a convex shape. Blending the distances themselves can bend the sides inwards, but 1 / distance can't.
			const f32 distance = radius / FMath::Lerp(
				GetInverseDistance(angle, corners[shape % 3]),
				GetInverseDistance(angle, corners[(shape + 1) % 3]),
				blend);

			const FVec2 point = FVec2(FMath::Sin(angle), -FMath::Cos(angle)) * distance;
			min = FVec2(FMath::Min(min.x, point.x), FMath::Min(min.y, point.y));
			max = FVec2(FMath::Max(max.x, point.x), FMath::Max(max.y, point.y));

			painter.PathInsert(center + point);
		}

		return FVec2(-min.x / (max.x - min.x), -min.y / (max.y - min.y));
	}
};

class ClockDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(ClockDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		// The animation only makes it repaint. The hands follow the real time.
		const auto now = std::chrono::system_clock::now();
		const std::time_t time = std::chrono::system_clock::to_time_t(now);
		const auto sinceEpoch = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
		const f32 milliseconds = (f32)(sinceEpoch.count() % 1000);

		DrawClock(painter, GetCell(0, 2), "Local", *std::localtime(&time), milliseconds);
		DrawClock(painter, GetCell(1, 2), "UTC", *std::gmtime(&time), milliseconds);
	}

private:

	void DrawClock(FPainter& painter, const FRect& cell, const FString& name, const std::tm& time, f32 milliseconds) const
	{
		constexpr f32 radius = 42.0f;

		const f32 seconds = (f32)time.tm_sec + milliseconds / 1000.0f;
		const f32 minutes = (f32)time.tm_min + seconds / 60.0f;
		const f32 hours = (f32)(time.tm_hour % 12) + minutes / 60.0f;

		// Everything is drawn pointing up from (0, 0) and turned into place.
		painter.PushTransform(FAffineTransform::Translation(cell.GetCenter()));

		painter.SetPen(FPen(TextColor(), 2.0f));
		painter.StrokeCircle(FVec2(), radius);

		for (int i = 0; i < 12; i++)
		{
			const bool isQuarter = i % 3 == 0;
			DrawHand(painter, (f32)i / 12.0f, radius - (isQuarter ? 10.0f : 7.0f), radius - 4.0f, FPen(TextColor(), isQuarter ? 2.0f : 1.0f));
		}

		DrawHand(painter, hours / 12.0f, 0.0f, 20.0f, FPen(LineColor(), 4.0f).Cap(EPenCap::Round));
		DrawHand(painter, minutes / 60.0f, 0.0f, 30.0f, FPen(LineColor(), 2.5f).Cap(EPenCap::Round));
		DrawHand(painter, seconds / 60.0f, -7.0f, 34.0f, FPen(FillColor(), 1.5f));

		painter.SetBrush(FillColor());
		painter.FillCircle(FVec2(), 3.0f);

		painter.PopTransform();

		DrawCaption(painter, cell, name);
	}

	static void DrawHand(FPainter& painter, f32 turn, f32 from, f32 to, const FPen& pen)
	{
		painter.PushTransform(FAffineTransform::RotationDegrees(turn * 360.0f));
		painter.SetPen(pen);
		painter.DrawLine(FVec2(0, -from), FVec2(0, -to));
		painter.PopTransform();
	}
};

class ShapesDemo : public PaintDemo
{
	FUSION_WIDGET(ShapesDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		struct FExample { const char* Name; FShape Shape; };

		const FExample examples[] = {
			{ "Rectangle",     FRectangle() },
			{ "Rounded",       FRoundedRectangle(12.0f) },
			{ "Mixed corners", FRoundedRectangle(28.0f, 4.0f, 28.0f, 4.0f) },
			{ "Circle",        FCircle() }
		};

		for (int i = 0; i < 4; i++)
		{
			const FRect cell = GetCell(i, 4);

			painter.SetBrush(FillColor());
			painter.SetPen(FPen(LineColor(), 2.0f));
			painter.FillAndStrokeShape(CenterInCell(cell, FVec2(64, 64)), examples[i].Shape);

			DrawCaption(painter, cell, examples[i].Name);
		}
	}
};

class PensDemo : public PaintDemo
{
	FUSION_WIDGET(PensDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		struct FExample { const char* Name; FPen Pen; };

		const FExample examples[] = {
			{ "1 px",   FPen::Solid(LineColor(), 1.0f) },
			{ "3 px",   FPen::Solid(LineColor(), 3.0f) },
			{ "6 px",   FPen::Solid(LineColor(), 6.0f) },
			{ "Dashed", FPen::Dashed(LineColor(), 4.0f, 10.0f, 8.0f) },
			{ "Dotted", FPen::Dotted(LineColor(), 4.0f, 6.0f) }
		};

		const FVec2 size = GetLayoutSize();
		const f32 rowHeight = size.y / 5.0f;

		for (int i = 0; i < 5; i++)
		{
			const FRect row = FRect::FromSize(0, (f32)i * rowHeight, size.x, rowHeight);
			const f32 y = row.GetCenter().y;

			painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 11));
			painter.SetPen(TextColor());
			painter.DrawText(row, examples[i].Name, ETextWrap::None, EHAlign::Left, EVAlign::Center);

			// The same pen with flat ends on the left, and round ends on the right.
			const f32 middle = (60.0f + size.x) * 0.5f;
			FPen pen = examples[i].Pen;
			painter.SetPen(pen);
			painter.DrawLine(FVec2(60, y), FVec2(middle - 10.0f, y));
			painter.SetPen(pen.Cap(EPenCap::Round));
			painter.DrawLine(FVec2(middle + 10.0f, y), FVec2(size.x - 4.0f, y));
		}
	}
};

class PathsDemo : public PaintDemo
{
	FUSION_WIDGET(PathsDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		// PathFill() only fills convex paths correctly. Strokes can have any form.
		const FRect polygonCell = GetCell(0, 4);
		painter.PathClear();
		for (int i = 0; i < 6; i++)
		{
			const f32 angle = FMath::PI / 3.0f * (f32)i;
			painter.PathInsert(polygonCell.GetCenter() + FVec2(FMath::Cos(angle), FMath::Sin(angle)) * 32.0f);
		}
		painter.SetBrush(FillColor());
		painter.SetPen(FPen(LineColor(), 2.0f));
		painter.PathFillAndStroke();
		DrawCaption(painter, polygonCell, "Polygon");

		const FRect arcCell = GetCell(1, 4);
		painter.PathClear();
		painter.PathArcTo(arcCell.GetCenter(), 30.0f, FMath::Deg2Rad(135.0f), FMath::Deg2Rad(405.0f));
		painter.SetPen(FPen(LineColor(), 6.0f));
		painter.PathStroke(false);
		DrawCaption(painter, arcCell, "Arc");

		const FRect quadraticCell = GetCell(2, 4);
		const FRect quadratic = CenterInCell(quadraticCell, FVec2(64, 50));
		painter.PathClear();
		painter.PathInsert(FVec2(quadratic.left, quadratic.bottom));
		painter.PathQuadraticCubicCurveTo(
			FVec2(quadratic.left, quadratic.bottom),
			FVec2(quadratic.GetCenter().x, quadratic.top - 40.0f),
			FVec2(quadratic.right, quadratic.bottom));
		painter.SetPen(FPen(LineColor(), 2.0f));
		painter.PathStroke(false);
		DrawCaption(painter, quadraticCell, "Quadratic");

		const FRect cubicCell = GetCell(3, 4);
		const FRect cubic = CenterInCell(cubicCell, FVec2(64, 50));
		painter.PathClear();
		painter.PathInsert(FVec2(cubic.left, cubic.bottom));
		painter.PathBezierCubicCurveTo(
			FVec2(cubic.left, cubic.bottom),
			FVec2(cubic.right, cubic.bottom),
			FVec2(cubic.left, cubic.top),
			FVec2(cubic.right, cubic.top));
		painter.SetPen(FPen(LineColor(), 2.0f));
		painter.PathStroke(false);
		DrawCaption(painter, cubicCell, "Cubic");
	}
};

class GradientBrushesDemo : public PaintDemo
{
	FUSION_WIDGET(GradientBrushesDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		struct FExample { const char* Name; FGradient Gradient; };

		FExample examples[] = {
			{ "0 degrees",  FGradient::Linear() },
			{ "45 degrees", FGradient::Linear(FMath::Deg2Rad(45.0f)) },
			{ "Radial",     FGradient::Radial(FVec2(0.5f, 0.5f), 0.5f) },
			{ "Conical",    FGradient::Conical(FVec2(0.5f, 0.5f), 0.0f) }
		};

		for (int i = 0; i < 4; i++)
		{
			const FRect cell = GetCell(i, 4);

			examples[i].Gradient
				.AddStop(FColor::RGBHex(0xFFC742), 0.0f)
				.AddStop(FColor::RGBHex(0xF06A8C), 0.5f)
				.AddStop(FColor::RGBHex(0x7C5CE6), 1.0f);

			painter.SetBrush(examples[i].Gradient);
			painter.FillRect(CenterInCell(cell, FVec2(64, 64)), FVec4(1, 1, 1, 1) * 8.0f);

			DrawCaption(painter, cell, examples[i].Name);
		}
	}
};

class GradientPensDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(GradientPensDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		// The first and last colors match, so the gradient has no seam when it moves around.
		FPen pen = FPen::Gradient(
			FGradient::Linear()
			.AddStop(FColor::RGBHex(0xFFC742), 0.0f)
			.AddStop(FColor::RGBHex(0xF06A8C), 0.33f)
			.AddStop(FColor::RGBHex(0x199EC7), 0.66f)
			.AddStop(FColor::RGBHex(0xFFC742), 1.0f),
			4.0f
		)
		.GradientOffset(Phase());

		const FRect arcLengthCell = GetCell(0, 3);
		painter.SetPen(pen.GradientSpace(EGradientSpace::ArcLength));
		painter.StrokeRect(CenterInCell(arcLengthCell, FVec2(72, 60)), FVec4(1, 1, 1, 1) * 12.0f);
		DrawCaption(painter, arcLengthCell, "Along the line");

		const FRect worldSpaceCell = GetCell(1, 3);
		painter.SetPen(pen.GradientSpace(EGradientSpace::WorldSpace));
		painter.StrokeRect(CenterInCell(worldSpaceCell, FVec2(72, 60)), FVec4(1, 1, 1, 1) * 12.0f);
		DrawCaption(painter, worldSpaceCell, "Across the shape");

		// Moving by exactly one dash and one gap per loop keeps the dashes from jumping.
		const FRect dashedCell = GetCell(2, 3);
		painter.SetPen(FPen::Dashed(LineColor(), 2.0f, 8.0f, 6.0f).DashPhase(Phase() * 14.0f));
		painter.StrokeRect(CenterInCell(dashedCell, FVec2(72, 60)), FVec4(1, 1, 1, 1) * 12.0f);
		DrawCaption(painter, dashedCell, "Moving dashes");
	}
};

class TransformsDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(TransformsDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		struct FExample { const char* Name; FAffineTransform Transform; };

		const f32 wave = FMath::Sin(Phase() * FMath::PI * 2.0f);

		const FExample examples[] = {
			{ "Rotate", FAffineTransform::RotationDegrees(20.0f + Phase() * 360.0f) },
			{ "Scale",  FAffineTransform::Scale(FVec2(1.3f + wave * 0.3f, 0.8f - wave * 0.3f)) },
			{ "Shear",  FAffineTransform::Shear(0.4f - wave * 0.4f, 0.0f) }
		};

		for (int i = 0; i < 3; i++)
		{
			const FRect cell = GetCell(i, 3);

			// The square is drawn around (0, 0), so that it turns and grows around its own center.
			painter.PushTransform(FAffineTransform::Translation(cell.GetCenter()) * examples[i].Transform);
			painter.SetBrush(FillColor());
			painter.SetPen(FPen(LineColor(), 2.0f));
			painter.FillAndStrokeRect(FRect(-22, -22, 22, 22), FVec4(1, 1, 1, 1) * 4.0f);
			painter.PopTransform();

			DrawCaption(painter, cell, examples[i].Name);
		}
	}
};

class ClippingDemo : public PaintDemo
{
	FUSION_WIDGET(ClippingDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FRect roundedCell = GetCell(0, 3);
		const FRect rounded = CenterInCell(roundedCell, FVec2(72, 64));
		painter.PushClip(rounded, FRoundedRectangle(16.0f));
		DrawStripes(painter, rounded);
		painter.PopClip();
		DrawCaption(painter, roundedCell, "Rounded");

		const FRect circleCell = GetCell(1, 3);
		const FRect circle = CenterInCell(circleCell, FVec2(64, 64));
		painter.PushClip(circle, FCircle());
		DrawStripes(painter, circle);
		painter.PopClip();
		DrawCaption(painter, circleCell, "Circle");

		// Only what is inside both circles is drawn.
		const FRect nestedCell = GetCell(2, 3);
		const FRect nested = CenterInCell(nestedCell, FVec2(96, 64));
		painter.PushClip(FRect::FromSize(nested.left, nested.top, 64, 64), FCircle());
		painter.PushClip(FRect::FromSize(nested.left + 32, nested.top, 64, 64), FCircle());
		DrawStripes(painter, nested);
		painter.PopClip();
		painter.PopClip();
		DrawCaption(painter, nestedCell, "Nested");
	}

private:

	void DrawStripes(FPainter& painter, const FRect& rect) const
	{
		painter.SetBrush(FillColor());
		painter.FillRect(rect);

		painter.SetPen(FPen(LineColor(), 4.0f));
		for (f32 x = rect.left - rect.GetSize().y; x < rect.right; x += 12.0f)
			painter.DrawLine(FVec2(x, rect.bottom), FVec2(x + rect.GetSize().y, rect.top));
	}
};

class ImagesDemo : public PaintDemo
{
	FUSION_WIDGET(ImagesDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		struct FExample { const char* Name; FBrush Brush; };

		const FBrush folder = FBrush::Image("embed:/Icons/Folder.png");

		const FExample examples[] = {
			{ "Fill",    FBrush(folder).ImageFit(EImageFit::Fill) },
			{ "Contain", FBrush(folder).ImageFit(EImageFit::Contain) },
			{ "Cover",   FBrush(folder).ImageFit(EImageFit::Cover) },
			{ "Tiled",   FBrush(folder).BrushTiling(EBrushTiling::TileXY).BrushSize(FVec2(18, 18)) }
		};

		for (int i = 0; i < 4; i++)
		{
			const FRect cell = GetCell(i, 4);
			const FRect rect = CenterInCell(cell, FVec2(72, 48));

			painter.SetBrush(FillColor());
			painter.FillRect(rect);
			painter.SetBrush(examples[i].Brush);
			painter.FillRect(rect);

			DrawCaption(painter, cell, examples[i].Name);
		}
	}
};

class TextDemo : public PaintDemo
{
	FUSION_WIDGET(TextDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FVec2 size = GetLayoutSize();
		const f32 middle = size.x * 0.5f;

		painter.SetPen(LineColor());
		painter.SetFont(FFont::Bold(FFont::kDefaultFamilyName, 30));
		painter.DrawText(FRect(0, 0, middle, 40), "Bold 30", ETextWrap::None, EHAlign::Left, EVAlign::Center);
		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 18));
		painter.DrawText(FRect(0, 40, middle, 68), "Regular 18", ETextWrap::None, EHAlign::Left, EVAlign::Center);
		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 11));
		painter.DrawText(FRect(0, 68, middle, 88), "Regular 11", ETextWrap::None, EHAlign::Left, EVAlign::Center);

		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 12));
		painter.SetPen(TextColor());
		painter.DrawText(FRect(middle, 0, size.x, size.y), "Long text wraps at the end of a word, and each line can be centered in the rectangle.",
			ETextWrap::Word, EHAlign::Center, EVAlign::Center);
	}
};

//! @brief Overlapping shapes. The fading comes from the widget's Opacity, so nothing here has to know about it.
class OpacityDemo : public PaintDemo
{
	FUSION_WIDGET(OpacityDemo, PaintDemo)
public:

	OpacityDemo()
	{
		m_FadesOnHover = false;
	}

	FUSION_PROPERTY(bool, FadesOnHover);

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FRect area = CenterInCell(FRect::FromSize(FVec2(), GetLayoutSize()), FVec2(124, 72));
		const FVec4 corners = FVec4(1, 1, 1, 1) * 8.0f;

		painter.SetBrush(FColor::RGBHex(0xF06A8C));
		painter.FillRect(FRect::FromSize(area.left, area.top, 80, 48), corners);

		const FRect front = FRect::FromSize(area.left + 44, area.top + 24, 80, 48);
		painter.SetBrush(FillColor());
		painter.FillRect(front, corners);

		painter.SetFont(FFont::Bold(FFont::kDefaultFamilyName, 16));
		painter.SetPen(LineColor());
		painter.DrawText(front, "Text", ETextWrap::None, EHAlign::Center, EVAlign::Center);
	}

	void OnMouseEnter(FMouseEvent& event) override
	{
		Super::OnMouseEnter(event);

		if (FadesOnHover())
			FadeTo(0.1f);
	}

	void OnMouseLeave(FMouseEvent& event) override
	{
		Super::OnMouseLeave(event);

		if (FadesOnHover())
			FadeTo(1.0f);
	}

private:

	// Without From(), it starts where the previous fade got to.
	void FadeTo(f32 opacity)
	{
		FAnimate_Tween(this, Opacity).To(opacity).Duration(0.4f).Play();
	}
};

class PaintingSampleWindow : public FScrollBox
{
	FUSION_WIDGET(PaintingSampleWindow, FScrollBox)
public:

	void Construct() override
	{
		Super::Construct();

		Name("Painting Samples");

		MinWidth(500);
		MinHeight(400);

		CanScrollVertical(true);
		CanScrollHorizontal(false);

		Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.HAlign(EHAlign::Fill)
			.Spacing(12)
			(
				CreateRow(
					CreateCard("Curves", FNew(CurvesDemo).Height(kDemoHeight)),
					CreateCard("Waves", FNew(WavesDemo).AlwaysPlays(true).Duration(6.0f).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Progress rings", FNew(ProgressRingsDemo).AlwaysPlays(true).Duration(6.0f).Height(kDemoHeight)),
					CreateCard("Circle reveal (point at it to play)", FNew(CircleRevealDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Loading spinners", FNew(SpinnersDemo).AlwaysPlays(true).Height(kDemoHeight)),
					CreateCard("Shape morph (point at it to play)", FNew(ShapeMorphDemo).Duration(6.0f).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Shapes", FNew(ShapesDemo).Height(kDemoHeight)),
					CreateCard("Paths", FNew(PathsDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Gradient brushes", FNew(GradientBrushesDemo).Height(kDemoHeight)),
					CreateCard("Gradient and moving pens (point at it to play)", FNew(GradientPensDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Pens (flat and round ends)", FNew(PensDemo).Height(kDemoHeight)),
					CreateCard("Transforms (point at it to play)", FNew(TransformsDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Clipping", FNew(ClippingDemo).Height(kDemoHeight)),
					CreateCard("Images", FNew(ImagesDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Analog clock", FNew(ClockDemo).AlwaysPlays(true).Height(kDemoHeight)),
					CreateCard("Text", FNew(TextDemo).Height(kDemoHeight))
				),

				CreateCard("Opacity (each piece fades on its own, so overlaps show through)",
					FNew(FHorizontalStack)
					.Spacing(12)
					(
						CreateOpacityExample("100%", FNew(OpacityDemo)),
						CreateOpacityExample("50%", FNew(OpacityDemo).Opacity(0.5f)),
						CreateOpacityExample("25%", FNew(OpacityDemo).Opacity(0.25f)),
						CreateOpacityExample("50% inside 50%", FNew(FDecoratedBox).Opacity(0.5f).Child(FNew(OpacityDemo).Opacity(0.5f))),
						CreateOpacityExample("Point at it to fade", FNew(OpacityDemo).FadesOnHover(true))
					)
				)
			)
		);
	}

private:

	static constexpr f32 kDemoHeight = 110.0f;

	FDecoratedBox& CreateCard(const FString& title, FWidget& demo)
	{
		return FNew(FDecoratedBox)
			.Style("Card")
			.Child(
				FNew(FVerticalStack)
				.ContentHAlign(EHAlign::Fill)
				.HAlign(EHAlign::Fill)
				.Spacing(10)
				(
					FNew(FLabel)
					.Text(title),

					demo
				)
			);
	}

	//! @brief The caption is not part of the example, so that it doesn't fade with it.
	FWidget& CreateOpacityExample(const FString& caption, FWidget& example)
	{
		return FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.Spacing(4)
			.FillRatio(1.0f)
			(
				example.Height(kDemoHeight - 22.0f),

				FNew(FLabel)
				.Text(caption)
				.Style("Caption")
				.HAlign(EHAlign::Center)
			);
	}

	FHorizontalStack& CreateRow(FWidget& left, FWidget& right)
	{
		return FNew(FHorizontalStack)
			.Spacing(12)
			(
				left.FillRatio(1.0f),
				right.FillRatio(1.0f)
			);
	}
};

class PaintingSampleTheme : public FHeliumDarkTheme
{
	FUSION_CLASS(PaintingSampleTheme, FHeliumDarkTheme)
public:

	void InitStyles() override
	{
		Super::InitStyles();

		MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(PaintingSampleWindow, "PaintingSampleWindow", Background, ContentPadding)
			{
				Extends("FScrollBox");

				Background     = theme->Get(WindowColor);
				ContentPadding = FMargin(1, 1, 1, 1) * 12.0f;
			}

			FUSION_STYLE(FDecoratedBox, "Card", Background, Shape, Padding)
			{
				Background = theme->Get(PanelColor);
				Shape      = FRoundedRectangle(theme->Get(CornerRadius));
				Padding    = FMargin(1, 1, 1, 1) * 12.0f;
			}

			FUSION_STYLE(FLabel, "Caption", Font, Color)
			{
				Font  = FFont::Regular(FFont::kDefaultFamilyName, 11);
				Color = theme->Get(FHeliumTheme::MutedTextColor);
			}

			FUSION_STYLE(PaintDemo, "PaintDemo", TextColor, LineColor, FillColor)
			{
				TextColor = theme->Get(FHeliumTheme::MutedTextColor);
				LineColor = theme->Get(FHeliumTheme::TextColor);
				FillColor = theme->Get(FHeliumTheme::AccentColor);
			}
		});
	}
};

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	app.SetTheme<PaintingSampleTheme>();

	app.CreateMainWindow<PaintingSampleWindow>();

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(900, 800);
#else
	app.SetInitialWindowSize(1350, 1200);
#endif

	return app.Run();
}
