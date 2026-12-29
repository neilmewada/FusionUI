#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	// ---------------------------------------------------------------
	// - ListBoxItem -

	FListBoxItem::FListBoxItem()
	{
		
	}

	void FListBoxItem::Construct()
	{
		Super::Construct();

		PropagatedStyleStates(EStyleState::All);
		StyleScopeBoundary(true);

		Child(
			FAssignNew(FLabel, m_Label)
			.SubStyle("Label")
			.Text("Button")
			.HAlign(EHAlign::Left)
			.VAlign(EVAlign::Center)
		);
	}

	// ---------------------------------------------------------------
	// - ListBox -

	FListBox::FListBox()
	{
		
	}

	void FListBox::Construct()
	{
		
	}

} // namespace Fusion
