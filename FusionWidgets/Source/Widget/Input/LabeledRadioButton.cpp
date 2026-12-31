#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FLabeledRadioButton::FLabeledRadioButton()
	{
		// Not stretched, so that the empty space after the label isn't clickable.
		m_HAlign = EHAlign::Left;
		m_VAlign = EVAlign::Center;
	}

	void FLabeledRadioButton::Construct()
	{
		Super::Construct();

		// The circle never gets the mouse or the focus itself, so it shows the states of this widget.
		PropagatedStyleStates(EStyleState::All);

		Child(
			FNew(FHorizontalStack)
			.PropagatedStyleStates(EStyleState::All)
			.ContentVAlign(EVAlign::Center)
			.Spacing(8)
			(
				// No sub-style, so that it looks like every other radio button.
				FAssignNew(FRadioButton, m_RadioButton)
				.Focusable(false),

				FAssignNew(FLabel, m_Label)
				.SubStyle("Label")
				.VAlign(EVAlign::Center)
			)
		);
	}

	void FLabeledRadioButton::OnClicked()
	{
		Super::OnClicked();

		m_RadioButton->Checked(true);
	}

} // namespace Fusion
