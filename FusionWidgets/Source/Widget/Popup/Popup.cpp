#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FPopup::FPopup()
	{
		
	}

	void FPopup::Close()
	{
		if (Ref<FSurface> surface = GetParentSurface())
		{
			surface->Close();
		}
	}
} // namespace Fusion
