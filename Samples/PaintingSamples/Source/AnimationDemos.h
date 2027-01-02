#pragma once

#include "PaintDemo.h"

#include <chrono>
#include <ctime>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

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

		painter.SetPen(FPen(TextColor().WithAlpha(0.15f), kThickness));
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

		painter.SetBrush(TextColor().WithAlpha(0.1f));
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

			painter.SetBrush(FillColor().WithAlpha(FMath::Lerp(0.3f, 1.0f, pulse)));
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
