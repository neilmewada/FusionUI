#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    //! @brief A check box with a label next to it. Clicking either one toggles it.
    class FUSIONWIDGETS_API FLabeledCheckBox : public FButton
    {
        FUSION_WIDGET(FLabeledCheckBox, FButton)
    protected:

        FLabeledCheckBox();

        void Construct() override;

        void OnClicked() override;

        // The box and the label act as one button, so a press on one can be released on the other.
        bool ShouldHitTestChildren([[maybe_unused]] FVec2 localMousePos) override { return false; }

    private: // - Internal -

        Ref<FCheckBox> m_CheckBox;
        Ref<FLabel> m_Label;

    public: // - Fusion Properties -

        FUSION_PROPERTY_FORWARD(bool,    Checked, m_CheckBox, Checked);
        FUSION_PROPERTY_FORWARD(FString, Text,    m_Label,    Text);

    };

} // namespace Fusion
