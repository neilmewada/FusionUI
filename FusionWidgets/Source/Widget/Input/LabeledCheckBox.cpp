#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FLabeledCheckBox::FLabeledCheckBox()
	{
		// Not stretched, so that the empty space after the label isn't clickable.
		m_HAlign = EHAlign::Left;
		m_VAlign = EVAlign::Center;
	}

	void FLabeledCheckBox::Construct()
	{
		Super::Construct();

		// The box never gets the mouse or the focus itself, so it shows the states of this widget.
		PropagatedStyleStates(EStyleState::All);

		Child(
			FNew(FHorizontalStack)
			.PropagatedStyleStates(EStyleState::All)
			.ContentVAlign(EVAlign::Center)
			.Spacing(8)
			(
				// No sub-style, so that it looks like every other check box.
				FAssignNew(FCheckBox, m_CheckBox)
				.Focusable(false),

				FAssignNew(FLabel, m_Label)
				.SubStyle("Label")
				.VAlign(EVAlign::Center)
			)
		);
	}

	void FLabeledCheckBox::OnClicked()
	{
		Super::OnClicked();

		m_CheckBox->ToggleCheck();
	}

} // namespace Fusion
