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

        void OnPropertyModified(const FName& propertyName) override;

        void OnClicked() override;

        void Paint(FPainter& painter) override;

    public: // - Public API -

        void ToggleCheck();

    public: // - Fusion Properties -

        FUSION_PROPERTY(bool, Checked);

        FUSION_STYLE_PROPERTIES(
			(FColor, CheckMarkColor, Paint)
        );

    };

} // namespace Fusion
