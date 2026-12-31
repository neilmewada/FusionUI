#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	static constexpr f32 kTickSize = 14.0f;

	FCheckBox::FCheckBox()
	{
		m_Padding.SetDefault(FMargin(4.0f));

		m_MinWidth = m_MaxWidth = kTickSize;
		m_MinHeight = m_MaxHeight = kTickSize;
		m_VAlign = EVAlign::Center;

		m_CheckMarkColor.SetDefault(FColors::White);
	}

	void FCheckBox::OnPropertyModified(const FName& propertyName)
	{
		Super::OnPropertyModified(propertyName);

		thread_local const FName checkedProperty = "Checked";

		if (propertyName == checkedProperty)
			SetStyleStateFlag(EStyleState::Checked, Checked());
	}

	void FCheckBox::OnClicked()
	{
		Super::OnClicked();

		ToggleCheck();
	}

	void FCheckBox::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		if (Checked())
		{
			FColor checkColor = CheckMarkColor();
			FMargin padding = Padding();
			FVec2 size = GetLayoutSize();

			FRect rect = FRect::FromSize(FVec2(), size);
			rect.left += padding.left;
			rect.top += padding.top;
			rect.right -= padding.right;
			rect.bottom -= padding.bottom;

			thread_local const FName checkMark = "embed:/Icons/CheckMark.png";

			painter.SetBrush(FBrush::Image(checkMark, checkColor));
			painter.FillRect(rect);
		}
	}

	void FCheckBox::ToggleCheck()
	{
		Checked(!Checked());
	}

} // namespace Fusion
