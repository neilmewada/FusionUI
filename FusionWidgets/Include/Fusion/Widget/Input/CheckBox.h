#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    class FUSIONWIDGETS_API FCheckBox : public FButton
    {
        FUSION_WIDGET(FCheckBox, FButton)
    protected:

        FCheckBox();

        void Construct() override;

        void OnClicked() override;

    public: // - Public API -

        static constexpr u32 kTickSize = 14;

        void Paint(FPainter& painter) override;

        void ToggleCheck();

    public: // - Fusion Properties -

        FUSION_PROPERTY(bool, Checked);

        FUSION_STYLE_PROPERTIES(
			(FColor, CheckMarkColor, Paint)
        );

    };

} // namespace Fusion
