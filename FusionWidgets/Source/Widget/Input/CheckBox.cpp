#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FCheckBox::FCheckBox()
	{
		m_Padding = FMargin(4.0f);

		m_MinWidth = m_MaxWidth = kTickSize;
		m_MinHeight = m_MaxHeight = kTickSize;
		m_VAlign = EVAlign::Center;
	}

	void FCheckBox::Construct()
	{
		Super::Construct();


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
			
			painter.SetBrush(FBrush("embed:/Icons/CheckMark.png", checkColor));
			painter.FillRect(rect);
		}
	}

	void FCheckBox::ToggleCheck()
	{
		Checked(!Checked());
	}

} // namespace Fusion
