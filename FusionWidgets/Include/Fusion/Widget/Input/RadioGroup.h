#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    FUSION_SIGNAL_TYPE(FRadioGroupSignal, i64 value);

    //! @brief A stack in which only one radio button is checked at a time. The radio buttons can be nested in other
    //! widgets inside it. Vertical by default.
    class FUSIONWIDGETS_API FRadioGroup : public FStackBox
    {
        FUSION_WIDGET(FRadioGroup, FStackBox)
    protected:

        FRadioGroup();

        void OnPropertyModified(const FName& propertyName) override;

    public: // - Public API -

        //! @brief Selects a value as if the user picked it, so it sends OnSelectionChanged if the value is different.
        void Select(i64 value);

    private: // - Internal -

        void UpdateRadioButtons(FWidget* parent);

    public: // - Fusion Properties -

        //! @brief The FRadioButton::Value() of the checked radio button. -1 if nothing is selected.
        //! Setting it from code does not send OnSelectionChanged.
        FUSION_PROPERTY(i64, SelectedValue);

        //! @brief The user picked a different radio button.
        FUSION_SIGNAL(FRadioGroupSignal, OnSelectionChanged);

    };

} // namespace Fusion
