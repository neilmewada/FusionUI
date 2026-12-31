#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    //! @brief A radio button with a label next to it. Clicking either one checks it.
    class FUSIONWIDGETS_API FLabeledRadioButton : public FButton
    {
        FUSION_WIDGET(FLabeledRadioButton, FButton)
    protected:

        FLabeledRadioButton();

        void Construct() override;

        void OnClicked() override;

        // The circle and the label act as one button, so a press on one can be released on the other.
        bool ShouldHitTestChildren([[maybe_unused]] FVec2 localMousePos) override { return false; }

    private: // - Internal -

        Ref<FRadioButton> m_RadioButton;
        Ref<FLabel> m_Label;

    public: // - Fusion Properties -

        FUSION_PROPERTY_FORWARD(bool,    Checked, m_RadioButton, Checked);
        FUSION_PROPERTY_FORWARD(i64,     Value,   m_RadioButton, Value);
        FUSION_PROPERTY_FORWARD(FString, Text,    m_Label,       Text);

    };

} // namespace Fusion
