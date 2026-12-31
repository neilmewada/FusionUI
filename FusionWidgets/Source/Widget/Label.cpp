#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FLabel::FLabel()
	{
		m_Color.SetDefault(FColors::White);
		m_Font.SetDefault(FFont::Regular(FFont::kDefaultFamilyName, FFont::kDefaultPointSize));
	}

	FVec2 FLabel::MeasureContent([[maybe_unused]] FVec2 availableSize)
	{
		if (Text().IsEmpty() || !Font().Valid())
			return m_DesiredSize = FVec2();

		FFontAtlas* atlas = GetApplication()->GetFontAtlas().Get();
		const f32 scale = Font().GetPointSize() / (f32)FFontAtlas::kSdfRenderSize;
		FFontMetrics metrics = atlas->GetScaledMetrics(Font());

		f32 width = 0.0f;
		FString text = Text();
		for (char32_t cp : text.Codepoints())
		{
			FGlyph glyph = atlas->FindOrAddGlyph(Font(), cp);
			if (glyph.IsValid())
				width += (f32)glyph.Advance * scale;
		}

		return m_DesiredSize = FVec2(width, metrics.Ascender - metrics.Descender);
	}

	void FLabel::ArrangeContent(FVec2 finalSize)
	{
		Super::ArrangeContent(finalSize);
	}

	void FLabel::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		if (Text().IsEmpty() || !Font().Valid())
			return;

		FFontAtlas* atlas = GetApplication()->GetFontAtlas().Get();
		FFontMetrics metrics = atlas->GetScaledMetrics(Font());

		painter.SetFont(Font());
		painter.SetPen(FPen(Color()));
		painter.DrawText(FVec2(0, metrics.Ascender), Text());
	}

} // namespace Fusion
