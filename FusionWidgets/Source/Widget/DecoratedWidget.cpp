#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FDecoratedWidget::FDecoratedWidget()
	{
		m_Shape.SetDefault(FRectangle());
		m_OutlineOffset.SetDefault(2.0f);
	}

	void FDecoratedWidget::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		FVec2 layoutSize = GetLayoutSize();
		FRect widgetRect = FRect(0, 0, layoutSize.width, layoutSize.height);

		painter.SetBrush(Background());
		painter.SetPen(Border());
		painter.FillAndStrokeShape(widgetRect, Shape());
	}

	void FDecoratedWidget::PaintOverContent(FPainter& painter)
	{
		Super::PaintOverContent(painter);

		if (!Enabled())
			return;

		FVec2 layoutSize = GetLayoutSize();
		FRect widgetRect = FRect(0, 0, layoutSize.width, layoutSize.height);

		FPen outline = Outline();
		if (Outline().IsValid())
		{
			painter.SetClipEnabled(false);

			const f32 expand = outline.GetThickness() * 0.5f + OutlineOffset();
			FRect outlineRect = widgetRect.Expand(expand);
			FShape outlineShape = Shape();

			if (outlineShape.GetShapeType() == EShapeType::RoundedRect)
			{
				// Rounder than the widget, or the gap would be uneven at the corners. Square corners stay square.
				FVec4 radii = outlineShape.GetCornerRadius();
				for (int i = 0; i < 4; i++)
				{
					if (radii[i] > 0)
						radii[i] = FMath::Max(radii[i] + expand, 0.0f);
				}
				outlineShape.SetCornerRadius(radii);
			}

			painter.SetBrush(FBrush());
			painter.SetPen(outline);
			painter.StrokeShape(outlineRect, outlineShape);

			painter.SetClipEnabled(true);
		}
	}
} // namespace Fusion
