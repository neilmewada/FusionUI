#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FRadioGroup;

    //! @brief A circle with a dot when checked. A click only ever checks it. Put several in an FRadioGroup
    //! to have only one checked at a time.
    class FUSIONWIDGETS_API FRadioButton : public FButton
    {
        FUSION_WIDGET(FRadioButton, FButton)
    protected:

        FRadioButton();

        void OnPropertyModified(const FName& propertyName) override;

        void OnClicked() override;

        void Paint(FPainter& painter) override;

        void SetParentSurfaceRecursive(Ref<FSurface> surface) override;

    public: // - Public API -

        //! @brief Selects its value in the group. Checks itself if it isn't in one.
        void Select();

    private: // - Internal -

        //! @brief Null if it isn't in a group. Not cached, because a parent can be added to a group later.
        Ref<FRadioGroup> FindGroup() const;

        void UpdateFromGroup();

    public: // - Fusion Properties -

        //! @brief The group sets this for its radio buttons. Use FRadioGroup::SelectedValue() there.
        FUSION_PROPERTY(bool, Checked);

        //! @brief What this radio button stands for in its FRadioGroup, such as an enum value.
        FUSION_STATE_PROPERTY(i64, Value);

        FUSION_STYLE_PROPERTIES(
			(FColor, DotColor, Paint)
        );

    };

} // namespace Fusion
