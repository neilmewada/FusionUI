#pragma once

#include "PaintDemo.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

//! @param getValue Takes how far along the line it is, and returns the height. Both go from 0 to 1.
template<typename TGetValue>
static TArray<FVec2> MakeLine(const FRect& rect, const TGetValue& getValue)
{
	constexpr int pointCount = 80;

	TArray<FVec2> points;
	for (int i = 0; i <= pointCount; i++)
	{
		const f32 x = (f32)i / (f32)pointCount;
		points.Add(FVec2(rect.left + rect.GetWidth() * x, rect.bottom - rect.GetHeight() * getValue(x)));
	}
	return points;
}

static void StrokeLine(FPainter& painter, const TArray<FVec2>& points, const FPen& pen)
{
	painter.PathClear();
	for (FVec2 point : points)
		painter.PathInsert(point);
	painter.SetPen(pen);
	painter.PathStroke(false);
}

//! @brief Areas filled with FPainter::FillBetween().
class CurvesDemo : public PaintDemo
{
	FUSION_WIDGET(CurvesDemo, PaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FColor blue = FColor::RGBHex(0x199EC7);
		const FColor purple = FColor::RGBHex(0x7C5CE6);
		const FColor pink = FColor::RGBHex(0xF06A8C);

		const FRect areaCell = GetCell(0, 3);
		const FRect area = areaCell.Expand(-8.0f);
		const TArray<FVec2> load = MakeLine(area, [] (f32 x) { return 0.5f + 0.25f * FMath::Sin(x * 9.0f) + 0.15f * FMath::Sin(x * 21.0f + 1.0f); });

		painter.SetBrush(FGradient::Linear(FMath::PI * 0.5f).AddStop(blue.WithAlpha(0.6f), 0.0f).AddStop(blue.WithAlpha(0.0f), 1.0f));
		painter.FillBetween(load, area.bottom);
		StrokeLine(painter, load, FPen(blue, 2.0f));
		DrawCaption(painter, areaCell, "Area");

		const FRect changeCell = GetCell(1, 3);
		const FRect change = changeCell.Expand(-8.0f);
		const f32 middle = change.GetCenter().y;
		const TArray<FVec2> changes = MakeLine(change, [] (f32 x) { return 0.5f + 0.45f * FMath::Sin(x * 14.0f) * (1.0f - x * 0.6f); });

		painter.SetBrush(purple.WithAlpha(0.35f));
		painter.FillBetween(changes, middle);
		painter.SetPen(FPen(LineColor(), 1.0f));
		painter.DrawLine(FVec2(change.left, middle), FVec2(change.right, middle));
		StrokeLine(painter, changes, FPen(purple, 2.0f));
		DrawCaption(painter, changeCell, "Above and below");

		const FRect bandCell = GetCell(2, 3);
		const FRect band = bandCell.Expand(-8.0f);
		auto average = [] (f32 x) { return 0.5f + 0.2f * FMath::Sin(x * 8.0f); };
		auto spread = [] (f32 x) { return 0.08f + 0.2f * x; };

		painter.SetBrush(pink.WithAlpha(0.3f));
		painter.FillBetween(
			MakeLine(band, [&] (f32 x) { return average(x) + spread(x); }),
			MakeLine(band, [&] (f32 x) { return average(x) - spread(x); }));
		StrokeLine(painter, MakeLine(band, average), FPen(pink, 2.0f));
		DrawCaption(painter, bandCell, "Between two lines");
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

//! @brief A chart that scrolls as if new values kept coming in.
class LiveChartDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(LiveChartDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		const FColor blue = FColor::RGBHex(0x199EC7);

		// Room on the right for the dot's glow and the value.
		FRect chart = FRect::FromSize(FVec2(), GetLayoutSize()).Expand(-4.0f);
		chart.right -= 44.0f;

		painter.SetPen(FPen(LineColor().WithAlpha(0.25f), 1.0f));
		for (int i = 0; i <= 4; i++)
		{
			const f32 y = chart.top + chart.GetHeight() * (f32)i / 4.0f;
			painter.DrawLine(FVec2(chart.left, y), FVec2(chart.right, y));
		}

		const TArray<FVec2> points = MakeLine(chart, [&] (f32 x) { return GetLoad(x * 0.5f + Phase()); });

		painter.SetBrush(FGradient::Linear(FMath::PI * 0.5f).AddStop(blue.WithAlpha(0.55f), 0.0f).AddStop(blue.WithAlpha(0.0f), 1.0f));
		painter.FillBetween(points, chart.bottom);
		StrokeLine(painter, points, FPen(blue, 2.0f));

		const FVec2 newest = points.Last();
		painter.SetBrush(FGradient::Glow(blue.WithAlpha(0.7f)));
		painter.FillCircle(newest, 12.0f);
		painter.SetBrush(FColors::White);
		painter.FillCircle(newest, 3.0f);

		const int percent = FMath::RoundToInt(GetLoad(0.5f + Phase()) * 100.0f);
		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 12));
		painter.SetPen(TextColor());
		painter.DrawText(FRect(newest.x + 12.0f, newest.y - 10.0f, newest.x + 48.0f, newest.y + 10.0f), FString::Format("{}%", percent),
			ETextWrap::None, EHAlign::Left, EVAlign::Center);
	}

private:

	//! @brief Made of whole waves, so that it repeats after 1 and the loop has no jump.
	static f32 GetLoad(f32 time)
	{
		const f32 angle = time * FMath::PI * 2.0f;
		return 0.48f + 0.2f * FMath::Sin(angle * 2.0f) + 0.13f * FMath::Sin(angle * 5.0f + 1.0f) + 0.07f * FMath::Sin(angle * 11.0f + 2.0f);
	}
};

//! @brief Each area is filled between its own line and the one below it.
class StackedAreasDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(StackedAreasDemo, AnimatedPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		// Speed is in whole waves per loop, so that the end of the loop fits its start.
		struct FArea { FColor Color; f32 Count; f32 Speed; f32 Start; };

		const FArea areas[] = {
			{ FColor::RGBHex(0x199EC7), 1.2f, 1.0f, 0.0f },
			{ FColor::RGBHex(0x7C5CE6), 1.7f, 2.0f, 0.3f },
			{ FColor::RGBHex(0xF06A8C), 0.9f, -1.0f, 0.6f }
		};

		const FRect rect = FRect::FromSize(FVec2(), GetLayoutSize()).Expand(-4.0f);
		TArray<FVec2> below = MakeLine(rect, [] (f32) { return 0.0f; });

		for (const FArea& area : areas)
		{
			TArray<FVec2> line = below;
			for (int i = 0; i < (int)line.Size(); i++)
			{
				const f32 x = (f32)i / (f32)(line.Size() - 1);
				const f32 wave = FMath::Sin((x * area.Count - Phase() * area.Speed + area.Start) * FMath::PI * 2.0f);
				line[i].y -= rect.GetHeight() * (0.2f + 0.12f * wave);
			}

			painter.SetBrush(area.Color.WithAlpha(0.35f));
			painter.FillBetween(line, below);
			StrokeLine(painter, line, FPen(area.Color, 2.0f));

			below = line;
		}
	}
};
