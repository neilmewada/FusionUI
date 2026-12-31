#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FMenuSection::FMenuSection()
	{

	}

	void FMenuSection::Construct()
	{
		Super::Construct();

		StyleScopeBoundary(true);

		Child(
			FNew(FHorizontalStack)
			.ContentVAlign(EVAlign::Center)
			.Spacing(8)
			(
				FAssignNew(FLabel, m_Label)
				.SubStyle("Label")
				.Excluded(true),

				FNew(FDecoratedBox)
				.SubStyle("Line")
				.VAlign(EVAlign::Center)
				.FillRatio(1.0f)
				.Height(1)
			)
		);
	}

} // namespace Fusion
