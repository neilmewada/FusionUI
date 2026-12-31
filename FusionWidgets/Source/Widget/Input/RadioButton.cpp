#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	static constexpr f32 kDotSize = 8.0f;

	FRadioButton::FRadioButton()
	{
		// As large as a check box.
		m_Padding = FMargin(7.0f);

		m_MinWidth = m_MaxWidth = kDotSize;
		m_MinHeight = m_MaxHeight = kDotSize;
		m_VAlign = EVAlign::Center;

		m_Shape = FCircle();
		m_DotColor = FColors::White;
	}

	void FRadioButton::OnPropertyModified(const FName& propertyName)
	{
		Super::OnPropertyModified(propertyName);

		thread_local const FName checkedProperty = "Checked";

		if (propertyName == checkedProperty)
			SetStyleStateFlag(EStyleState::Selected, Checked());
	}

	void FRadioButton::OnClicked()
	{
		Super::OnClicked();

		Checked(true);
	}

	void FRadioButton::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		if (Checked())
		{
			const FMargin padding = Padding();
			const FVec2 size = GetLayoutSize();

			painter.SetBrush(DotColor());
			painter.FillShape(FRect(padding.left, padding.top, size.width - padding.right, size.height - padding.bottom), FCircle());
		}
	}

} // namespace Fusion
