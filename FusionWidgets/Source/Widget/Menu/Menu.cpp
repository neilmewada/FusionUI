#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	static void RefreshChecksInside(Ref<FWidget> widget)
	{
		for (int i = 0; i < widget->GetChildCount(); i++)
		{
			Ref<FWidget> child = widget->GetChildAt(i);
			if (!child)
				continue;

			if (Ref<FMenuItem> item = child->Cast<FMenuItem>())
				item->RefreshCheck();
			else
				RefreshChecksInside(child);
		}
	}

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

	void FMenu::RefreshChecks()
	{
		RefreshChecksInside(m_ContentBox);
	}

} // namespace Fusion
