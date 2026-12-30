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

} // namespace Fusion
