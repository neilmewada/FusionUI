#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    class FUSIONWIDGETS_API FRadioButton : public FButton
    {
        FUSION_WIDGET(FRadioButton, FButton)
    protected:

        FRadioButton();

        void Construct() override;

    public: // - Fusion Properties -

    };

} // namespace Fusion
