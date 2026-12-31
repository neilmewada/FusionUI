#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FMenu;

    enum class EMenuItemCheck
    {
	    None = 0,
        CheckBox,
        Radio
    };
    
    class FUSIONWIDGETS_API FMenuItem : public FButton
    {
        FUSION_WIDGET(FMenuItem, FButton)
    protected:

        FMenuItem();

        void Construct() override;

        void OnClicked() override;

        void SetParentSurfaceRecursive(Ref<FSurface> surface) override;

    public: // - Public API -

        //! @brief Asks IsChecked again. FMenu::RefreshChecks() does this for every item.
        void RefreshCheck();

    private: // - Internal -

        void ChangeCheckType(EMenuItemCheck checkType);

        //! @brief Only the check box or radio button was clicked, not the rest of the item.
        void OnCheckClicked();

        WeakRef<FMenu> m_ParentMenu;

        Ref<FImageBox> m_Icon;
        Ref<FLabel> m_Label;

        Ref<FCompoundWidget> m_CheckContainer;
        Ref<FCheckBox> m_CheckBox;
        Ref<FRadioButton> m_RadioButton;

        EMenuItemCheck m_CheckType = EMenuItemCheck::None;

    public: // - Fusion Properties -

        FUSION_PROPERTY_FORWARD(FString, Text, m_Label, Text);

        FUSION_PROPERTY_GET(FName, Icon)
        {
            return m_Icon->Image();
        }

        FUSION_PROPERTY_SET(FName, Icon)
        {
            self.m_Icon->Image(value).Excluded(!value.IsValid());
            return self;
        }

        FUSION_PROPERTY_GET(EMenuItemCheck, CheckType)
        {
            return m_CheckType;
        }

        FUSION_PROPERTY_SET(EMenuItemCheck, CheckType)
        {
            self.ChangeCheckType(value);
            return self;
        }

        //! @brief Says if the item is checked. Asked when the menu opens, and after any check in the menu is clicked.
        FUSION_STATE_PROPERTY(FDelegate<bool()>, IsChecked);

    };

} // namespace Fusion
