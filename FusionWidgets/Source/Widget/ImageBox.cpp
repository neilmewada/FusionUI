#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FImageBox::FImageBox()
	{
		m_Tint.SetDefault(FColors::White);
		m_Fit.SetDefault(EImageFit::Contain);
	}

	FVec2 FImageBox::MeasureContent([[maybe_unused]] FVec2 availableSize)
	{
		const FMargin padding = Padding();
		const FVec2 imageSize = GetImageSize();

		return m_DesiredSize = ApplyLayoutConstraints(FVec2(
			imageSize.x + padding.left + padding.right,
			imageSize.y + padding.top + padding.bottom
		));
	}

	void FImageBox::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		const FMargin padding = Padding();
		const FVec2 imageSize = GetImageSize();

		FRect rect = FRect::FromSize(FVec2(), GetLayoutSize());
		rect.left += padding.left;
		rect.top += padding.top;
		rect.right -= padding.right;
		rect.bottom -= padding.bottom;

		if (imageSize.x <= 0 || imageSize.y <= 0 || rect.right <= rect.left || rect.bottom <= rect.top)
			return;

		// Without a brush size, the painter divides the image's size by the DPI scale, which wouldn't match the measured size.
		painter.SetBrush(FBrush::Image(Image(), Tint()).ImageFit(Fit()).BrushSize(imageSize));
		painter.FillRect(rect);
	}

	FVec2 FImageBox::GetImageSize() const
	{
		Ref<FApplicationInstance> application = GetApplication();
		if (!application || !Image().IsValid())
			return FVec2();

		const FImageAtlas::FAtlasItem item = application->GetImageAtlas()->FindImage(Image());

		return FVec2((f32)item.width, (f32)item.height);
	}

} // namespace Fusion
