#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	//! @brief Finds the items inside other widgets too.
	template<typename TCallback>
	static void ForEachItem(Ref<FWidget> widget, const TCallback& callback)
	{
		for (int i = 0; i < widget->GetChildCount(); i++)
		{
			Ref<FWidget> child = widget->GetChildAt(i);
			if (!child)
				continue;

			if (Ref<FMenuItem> item = child->Cast<FMenuItem>())
				callback(*item);
			else
				ForEachItem(child, callback);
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

	void FMenu::SetParentSurfaceRecursive(Ref<FSurface> surface)
	{
		Super::SetParentSurfaceRecursive(surface);

		if (!surface)
			return;

		AlignItems();
		RefreshChecks();
	}

	void FMenu::RefreshChecks()
	{
		ForEachItem(m_ContentBox, [](FMenuItem& item) { item.RefreshCheck(); });
	}

	void FMenu::AlignItems()
	{
		bool hasCheck = false;
		bool hasIcon = false;

		ForEachItem(m_ContentBox, [&](FMenuItem& item)
		{
			hasCheck |= item.CheckType() != EMenuItemCheck::None;
			hasIcon |= item.Icon().IsValid();
		});

		ForEachItem(m_ContentBox, [&](FMenuItem& item) { item.ReserveSpace(hasCheck, hasIcon); });
	}

} // namespace Fusion
