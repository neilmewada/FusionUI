#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FMenu::FMenu()
	{
		
	}

	void FMenu::Construct()
	{
		Super::Construct();

		StyleScopeBoundary(true);

		Child(
			FNew(FScrollBox)
			.CanScrollHorizontal(false)
			.CanScrollVertical(true)
			.VerticalScrollVisibility(EScrollbarVisibility::Auto)
			.Child(
				FAssignNew(FVerticalStack, m_ContentBox)
				.ContentHAlign(EHAlign::Fill)
			)
		);
	}

} // namespace Fusion
