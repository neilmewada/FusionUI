#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FRadioGroup::FRadioGroup()
	{
		m_Direction = EStackDirection::Vertical;
		m_SelectedValue = -1;
	}

	void FRadioGroup::OnPropertyModified(const FName& propertyName)
	{
		Super::OnPropertyModified(propertyName);

		thread_local const FName selectedValueProperty = "SelectedValue";

		if (propertyName == selectedValueProperty)
			UpdateRadioButtons(this);
	}

	void FRadioGroup::Select(i64 value)
	{
		if (SelectedValue() == value)
			return;

		SelectedValue(value);
		m_OnSelectionChanged.Broadcast(value);
	}

	void FRadioGroup::UpdateRadioButtons(FWidget* parent)
	{
		for (int i = 0; i < (int)parent->GetChildCount(); i++)
		{
			Ref<FWidget> child = parent->GetChildAt(i);

			// A nested group takes care of its own radio buttons.
			if (!child || child->Cast<FRadioGroup>())
				continue;

			if (Ref<FRadioButton> radioButton = child->Cast<FRadioButton>())
				radioButton->Checked(radioButton->Value() == SelectedValue());

			UpdateRadioButtons(child.Get());
		}
	}

} // namespace Fusion
