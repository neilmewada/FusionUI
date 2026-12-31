#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    //! @brief A circle with a dot when checked. A click only ever checks it. It does not know about the other radio
    //! buttons of its group, so whoever owns them unchecks those.
    class FUSIONWIDGETS_API FRadioButton : public FButton
    {
        FUSION_WIDGET(FRadioButton, FButton)
    protected:

        FRadioButton();

        void OnPropertyModified(const FName& propertyName) override;

        void OnClicked() override;

        void Paint(FPainter& painter) override;

    public: // - Fusion Properties -

        FUSION_PROPERTY(bool, Checked);

        FUSION_STYLE_PROPERTIES(
			(FColor, DotColor, Paint)
        );

    };

} // namespace Fusion
