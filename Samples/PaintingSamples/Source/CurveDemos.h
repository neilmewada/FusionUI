#pragma once

#include "PaintDemo.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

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
