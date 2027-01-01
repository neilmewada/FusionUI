#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    FHeliumTheme::FHeliumTheme(Ref<FTheme> parent) : Super(parent)
    {
	    
    }

    void FHeliumTheme::InitStyles()
    {
        Super::InitStyles();

        MergeStyleSheet(FUSION_STYLE_SHEET
        {
            
        });
    }

} // namespace Fusion
