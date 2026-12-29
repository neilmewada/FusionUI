#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FScrollBox;
    class FVerticalStack;

    FUSION_SIGNAL_TYPE(FListBoxSignal, int index);

    //! @brief One row of an FListBox.
    class FUSIONWIDGETS_API FListBoxItem : public FButton
    {
        FUSION_WIDGET(FListBoxItem, FButton)
    protected:

        FListBoxItem();

        void Construct() override;

    public: // - Public API -

        void SetSelected(bool selected) { SetStyleStateFlag(EStyleState::Selected, selected); }

    private:

        Ref<FLabel> m_Label;

    public: // - Fusion Properties -

        FUSION_PROPERTY_FORWARD(FString, Text, m_Label, Text);
    };
    
    //! @brief A scrollable list of text options, with at most one selected.
    class FUSIONWIDGETS_API FListBox : public FDecoratedBox
    {
        FUSION_WIDGET(FListBox, FDecoratedBox)
    protected:

        FListBox();

        void Construct() override;

        void OnPropertyModified(const FName& propertyName) override;

    private: // - Internal -

        void RebuildItems();
        void UpdateSelectedItem();

        void HandleItemClicked(int index);

        Ref<FScrollBox> m_ScrollBox;
        Ref<FVerticalStack> m_ItemStack;

    public: // - Fusion Properties -

        FUSION_PROPERTY(TArray<FString>, Options);

        //! @brief -1 if nothing is selected. Setting it from code does not send OnSelectionChanged.
        FUSION_PROPERTY(int, SelectedIndex);

        //! @brief The user picked a different option.
        FUSION_SIGNAL(FListBoxSignal, OnSelectionChanged);

        //! @brief The user clicked an option, even the one already selected. Sent after OnSelectionChanged.
        FUSION_SIGNAL(FListBoxSignal, OnItemClicked);

    };

} // namespace Fusion
