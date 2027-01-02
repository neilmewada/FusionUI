#pragma once

#include "PaintDemo.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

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

private:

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
