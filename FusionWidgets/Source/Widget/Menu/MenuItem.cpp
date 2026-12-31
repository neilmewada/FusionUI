#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FMenuItem::FMenuItem()
	{
		
	}

	void FMenuItem::Construct()
	{
		Super::Construct();

		StyleScopeBoundary(true);

		Child(
			FNew(FHorizontalStack)
			.HAlign(EHAlign::Fill)
			.ContentVAlign(EVAlign::Center)
			(
				FAssignNew(FCompoundWidget, m_CheckContainer),

				FAssignNew(FImageBox, m_Icon)
				.SubStyle("Icon"),

				FAssignNew(FLabel, m_Label)
				.SubStyle("Label")
			)
		);
	}

	void FMenuItem::OnAttachedToParent(Ref<FWidget> parent)
	{
		Super::OnAttachedToParent(parent);

		for (Ref<FWidget> widget = GetParentWidget(); widget; widget = widget->GetParentWidget())
		{
			if (Ref<FMenu> menu = widget->Cast<FMenu>())
			{
				m_ParentMenu = menu;
				break;
			}
		}
	}

	void FMenuItem::ChangeCheckType(EMenuItemCheck checkType)
	{
		if (m_CheckType == checkType)
			return;

		if (m_CheckBox.IsValid())
		{
			m_CheckBox->DetachFromParent();
			m_CheckBox = nullptr;
		}
	}

} // namespace Fusion
