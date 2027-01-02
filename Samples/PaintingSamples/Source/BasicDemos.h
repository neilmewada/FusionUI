#pragma once

#include "PaintDemo.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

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
