#pragma once

#include "PaintDemo.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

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

//! @brief Soft lights and moving color rings, which the gradient animations are built from.
class GlowPaintDemo : public AnimatedPaintDemo
{
	FUSION_WIDGET(GlowPaintDemo, AnimatedPaintDemo)
protected:

	static constexpr f32 kFullTurn = FMath::PI * 2.0f;

	static void DrawGlow(FPainter& painter, FVec2 center, f32 radius, const FColor& color, f32 alpha)
	{
		painter.SetBrush(FGradient::Glow(color.WithAlpha(alpha)));
		painter.FillCircle(center, radius);
	}

	//! @brief Ends with the color it starts with, so that the ring has no visible seam.
	static FGradient MakeColorRing(std::initializer_list<FColor> colors, f32 angle, f32 alpha = 1.0f)
	{
		FGradient ring = FGradient::Conical(FVec2(0.5f, 0.5f), angle);

		int i = 0;
		for (const FColor& color : colors)
			ring.AddStop(color.WithAlpha(alpha), (f32)i++ / (f32)colors.size());

		ring.AddStop(colors.begin()->WithAlpha(alpha), 1.0f);
		return ring;
	}
};

class AuroraDemo : public GlowPaintDemo
{
	FUSION_WIDGET(AuroraDemo, GlowPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		// Speeds are in turns per loop. They are whole numbers, so that the end of the loop fits its start.
		struct FLight { FColor Color; FVec2 Center; FVec2 Reach; f32 SpeedX; f32 SpeedY; f32 Shift; f32 Radius; };
		const FLight lights[] = {
			{ FColor::RGBHex(0x2B3BFF), FVec2(0.20f, 0.70f), FVec2(0.16f, 0.30f), 1.0f, 2.0f, 0.00f, 0.42f },
			{ FColor::RGBHex(0x8A2BE2), FVec2(0.80f, 0.30f), FVec2(0.18f, 0.35f), 2.0f, 1.0f, 0.30f, 0.40f },
			{ FColor::RGBHex(0x00D9C0), FVec2(0.40f, 0.15f), FVec2(0.30f, 0.30f), 1.0f, 2.0f, 0.55f, 0.30f },
			{ FColor::RGBHex(0xFF3D81), FVec2(0.65f, 0.90f), FVec2(0.28f, 0.30f), 2.0f, 1.0f, 0.75f, 0.30f },
			{ FColor::RGBHex(0xFFB347), FVec2(0.95f, 0.85f), FVec2(0.20f, 0.35f), 1.0f, 1.0f, 0.15f, 0.20f }
		};

		const FVec2 size = GetLayoutSize();
		const FRect area = FRect(FVec2(), size);

		painter.PushClip(area, FRoundedRectangle(FVec4(1, 1, 1, 1) * 8.0f));

		painter.SetBrush(FColor::RGBHex(0x0B0A24));
		painter.FillRect(area);

		for (const FLight& light : lights)
		{
			const FVec2 offset = FVec2(
				FMath::Sin((Phase() * light.SpeedX + light.Shift) * kFullTurn) * light.Reach.x,
				FMath::Cos((Phase() * light.SpeedY + light.Shift) * kFullTurn) * light.Reach.y
			);

			DrawGlow(painter, (light.Center + offset) * size, light.Radius * size.x, light.Color, 0.9f);
		}

		painter.PopClip();
	}
};

class GlowingBorderDemo : public GlowPaintDemo
{
	FUSION_WIDGET(GlowingBorderDemo, GlowPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		constexpr int haloLayers = 14;
		constexpr f32 borderThickness = 2.0f;

		const FRect box = CenterInCell(FRect(FVec2(), GetLayoutSize()), FVec2(320, 64));
		const std::initializer_list<FColor> colors = {
			FColor::RGBHex(0x3D8BFF), FColor::RGBHex(0xA259FF), FColor::RGBHex(0xFF4F8B), FColor::RGBHex(0xFF9F43), FColor::RGBHex(0xFF4F8B), FColor::RGBHex(0xA259FF)
		};
		const f32 angle = Phase() * 3.0f * kFullTurn;
		const f32 breath = 0.5f + 0.5f * FMath::Sin(Phase() * 4.0f * kFullTurn);

		// There is no blur yet. Many faint boxes, each a bit bigger than the last, look close to one.
		painter.SetBrush(MakeColorRing(colors, angle, 0.055f));
		for (int i = haloLayers; i > 0; i--)
			FillGrown(painter, box, (f32)i * FMath::Lerp(1.6f, 2.6f, breath));

		painter.SetBrush(MakeColorRing(colors, angle));
		FillGrown(painter, box, 0.0f);

		painter.SetBrush(FColor::RGBHex(0x17171C));
		FillGrown(painter, box, -borderThickness);

		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 18));
		painter.SetPen(FColors::White);
		painter.DrawText(box, "Ask me anything", ETextWrap::None, EHAlign::Center, EVAlign::Center);
	}

private:

	//! @brief Fills a box with round ends that is bigger on every side.
	static void FillGrown(FPainter& painter, const FRect& box, f32 amount)
	{
		const FRect grown = box.Expand(amount);
		painter.FillRect(grown, FVec4(1, 1, 1, 1) * grown.GetHeight() * 0.5f);
	}
};

class OrbsDemo : public GlowPaintDemo
{
	FUSION_WIDGET(OrbsDemo, GlowPaintDemo)
public:

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		DrawOrb(painter, 0, FColor::RGBHex(0x2F6BFF), FColor::RGBHex(0xC04DFF), FColor::RGBHex(0x35E0FF));
		DrawOrb(painter, 1, FColor::RGBHex(0xFF3D6E), FColor::RGBHex(0xFF9A3D), FColor::RGBHex(0xB03DFF));
		DrawOrb(painter, 2, FColor::RGBHex(0x00B894), FColor::RGBHex(0x2F9BFF), FColor::RGBHex(0xB6FF6B));
	}

private:

	void DrawOrb(FPainter& painter, int index, const FColor& a, const FColor& b, const FColor& c) const
	{
		const f32 phase = Phase() + (f32)index * 0.27f;
		const FVec2 size = GetLayoutSize();
		const FVec2 center = FVec2(size.x * ((f32)index + 0.5f) / 3.0f, size.y * 0.5f);
		const f32 radius = size.y * 0.34f * (1.0f + 0.03f * FMath::Sin(phase * 4.0f * kFullTurn));

		DrawGlow(painter, center, size.y * 0.5f, a, 0.75f);

		painter.PushClip(FRect::FromSize(center - FVec2(radius, radius), FVec2(radius, radius) * 2.0f), FCircle());

		painter.SetBrush(MakeColorRing({ a, b, c, b }, phase * 2.0f * kFullTurn));
		painter.FillCircle(center, radius);

		// Hides the point where all the colors of the ring meet.
		DrawGlow(painter, center, radius * 0.7f, b, 1.0f);

		// Lights that circle at different speeds, some of them backwards, make the colors swirl.
		DrawGlow(painter, center + GetOrbit(phase * 3.0f) * radius * 0.6f, radius, c, 0.9f);
		DrawGlow(painter, center + GetOrbit(0.4f - phase * 2.0f) * radius * 0.7f, radius, b, 0.9f);
		DrawGlow(painter, center + GetOrbit(0.7f + phase) * radius * 0.5f, radius * 0.9f, a, 0.9f);
		DrawGlow(painter, center + GetOrbit(phase * 4.0f) * radius * 0.25f, radius * 0.6f, FColors::White, 0.55f);

		// A darker rim and a highlight make it look like a ball.
		painter.SetBrush(FGradient::Radial(FVec2(0.45f, 0.4f), 0.65f)
			.AddStop(FColors::Black.WithAlpha(0.0f), 0.55f)
			.AddStop(FColors::Black.WithAlpha(0.55f), 1.0f));
		painter.FillCircle(center, radius);
		DrawGlow(painter, center - FVec2(0.35f, 0.5f) * radius, radius * 0.45f, FColors::White, 0.6f);

		painter.PopClip();
	}

	static FVec2 GetOrbit(f32 turns)
	{
		return FVec2(FMath::Cos(turns * kFullTurn), FMath::Sin(turns * kFullTurn));
	}
};

//! @brief Tiles lit by one light. It wanders by itself, and follows the mouse while that is over them.
class LightTilesDemo : public GlowPaintDemo
{
	FUSION_WIDGET(LightTilesDemo, GlowPaintDemo)
public:

	LightTilesDemo()
	{
		m_MouseLight = FVec2();
		m_Follow = 0.0f;
	}

	//! @brief Where the light is when it follows the mouse.
	FUSION_PROPERTY(FVec2, MouseLight);

	//! @brief 0 if the light wanders, 1 if it follows the mouse.
	FUSION_PROPERTY(f32, Follow);

	void OnMouseEnter(FMouseEvent& event) override
	{
		Super::OnMouseEnter(event);

		if (Follow() < 0.01f)
			MouseLight(GlobalToLocalPoint(event.MousePosition));

		FollowMouse(1.0f);
	}

	void OnMouseLeave(FMouseEvent& event) override
	{
		Super::OnMouseLeave(event);

		FollowMouse(0.0f);
	}

	FEventReply OnMouseMove(FMouseEvent& event) override
	{
		// Each move only gives the spring a new target. It keeps its speed, so the light never stutters.
		FAnimate_Spring(this, MouseLight).Target(GlobalToLocalPoint(event.MousePosition)).Stiffness(120.0f).Damping(20.0f).Play();

		return Super::OnMouseMove(event);
	}

	void Paint(FPainter& painter) override
	{
		Super::Paint(painter);

		constexpr f32 gap = 5.0f;
		constexpr int rowCount = 5;
		constexpr f32 lightRadius = 130.0f;
		const FVec4 corners = FVec4(1, 1, 1, 1) * 5.0f;

		const FVec2 size = GetLayoutSize();
		const f32 tileSize = (size.y - gap * (f32)(rowCount - 1)) / (f32)rowCount;
		const int columnCount = FMath::FloorToInt((size.x + gap) / (tileSize + gap));
		const f32 left = (size.x - (f32)columnCount * (tileSize + gap) + gap) * 0.5f;

		const FVec2 wandering = FVec2(
			0.5f + 0.42f * FMath::Sin(Phase() * 2.0f * kFullTurn),
			0.5f + 0.40f * FMath::Sin(Phase() * 3.0f * kFullTurn)
		) * size;
		const FVec2 light = wandering + (MouseLight() - wandering) * Follow();

		// The light changes color from side to side. Going straight from blue to pink would pass through gray.
		const f32 side = FMath::Clamp01(light.x / size.x) * 2.0f;
		const FColor blue = FColor::RGBHex(0x2FC4FF), purple = FColor::RGBHex(0x9A5CFF), pink = FColor::RGBHex(0xFF4F9A);
		const FColor color = side < 1.0f
			? FAnimatable<FColor>::Lerp(blue, purple, side)
			: FAnimatable<FColor>::Lerp(purple, pink, side - 1.0f);

		for (int i = 0; i < rowCount * columnCount; i++)
		{
			const FVec2 position = FVec2(left + (f32)(i % columnCount) * (tileSize + gap), (f32)(i / columnCount) * (tileSize + gap));
			const FRect tile = FRect::FromSize(position, FVec2(tileSize, tileSize));
			const FRect inside = tile.Expand(-1.0f);

			// Every tile has the same light in its gradient, seen from where the tile is.
			const FVec2 center = (light - position) / tileSize;
			const f32 radius = lightRadius / tileSize;

			painter.SetBrush(FColor::RGBHex(0x2E2E33));
			painter.FillRect(tile, corners);
			painter.SetBrush(FGradient::Glow(color, center, radius));
			painter.FillRect(tile, corners);

			// Covering all but the edge keeps the edge bright and the inside dim.
			painter.SetBrush(FColor::RGBHex(0x1B1B1F));
			painter.FillRect(inside, corners);
			painter.SetBrush(FGradient::Glow(color.WithAlpha(0.35f), center, radius));
			painter.FillRect(inside, corners);
		}
	}

private:

	void FollowMouse(f32 follow)
	{
		FAnimate_Spring(this, Follow).Target(follow).Stiffness(60.0f).Damping(16.0f).Play();
	}
};
