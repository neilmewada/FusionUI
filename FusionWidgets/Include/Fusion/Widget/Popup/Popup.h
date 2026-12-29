#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    class FUSIONWIDGETS_API FPopup : public FDecoratedBox
    {
        FUSION_WIDGET(FPopup, FDecoratedBox)
    protected:

        FPopup();

    public: // - Public API -

        void Close();

    private: // - Internal -


    };
    
} // namespace Fusion
