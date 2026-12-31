#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	static constexpr f32 kDotSize = 8.0f;

	FRadioButton::FRadioButton()
	{
		// As large as a check box.
		m_Padding.SetDefault(FMargin(7.0f));

		m_MinWidth = m_MaxWidth = kDotSize;
		m_MinHeight = m_MaxHeight = kDotSize;
		m_VAlign = EVAlign::Center;

		m_Shape.SetDefault(FCircle());
		m_DotColor.SetDefault(FColors::White);
	}

	void FRadioButton::OnPropertyModified(const FName& propertyName)
	{
		Super::OnPropertyModified(propertyName);

		thread_local const FName checkedProperty = "Checked";
		thread_local const FName valueProperty = "Value";

		if (propertyName == checkedProperty)
			SetStyleStateFlag(EStyleState::Selected, Checked());
		else if (propertyName == valueProperty)
			UpdateFromGroup();
	}

	void FRadioButton::OnClicked()
	{
		Super::OnClicked();

		Select();
	}

	void FRadioButton::SetParentSurfaceRecursive(Ref<FSurface> surface)
	{
		Super::SetParentSurfaceRecursive(surface);

		// The group's value is usually set before its radio buttons are added.
		if (surface)
			UpdateFromGroup();
	}

	void FRadioButton::Select()
	{
		if (Ref<FRadioGroup> group = FindGroup())
			group->Select(Value());
		else
			Checked(true);
	}

	Ref<FRadioGroup> FRadioButton::FindGroup() const
	{
		for (Ref<FWidget> widget = GetParentWidget(); widget; widget = widget->GetParentWidget())
		{
			if (Ref<FRadioGroup> group = widget->Cast<FRadioGroup>())
				return group;
		}

		return nullptr;
	}

	void FRadioButton::UpdateFromGroup()
	{
		if (Ref<FRadioGroup> group = FindGroup())
			Checked(Value() == group->SelectedValue());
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
