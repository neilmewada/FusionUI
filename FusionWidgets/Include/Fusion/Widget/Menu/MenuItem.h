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

        void OnMouseEnter(FMouseEvent& event) override;
        void OnMouseLeave(FMouseEvent& event) override;

    public: // - Public API -

        //! @brief Asks IsChecked again. FMenu::RefreshChecks() does this for every item.
        void RefreshCheck();

        //! @brief Closes the menu's other submenu. Does nothing if this one is already open, or if there is none.
        void OpenSubMenu();

        //! @brief Shows or removes the space for a check and an icon, even if this item has none. Used by FMenu::AlignItems().
        void ReserveSpace(bool forCheck, bool forIcon);

    private: // - Internal -

        void ChangeCheckType(EMenuItemCheck checkType);

        //! @brief Only the check box or radio button was clicked, not the rest of the item.
        void OnCheckClicked();

        void OnSubMenuClosed(FPopup* popup);

        //! @brief Null if it isn't in a menu.
        Ref<FMenu> FindMenu() const;

        Ref<FImageBox> m_Icon;
        Ref<FLabel> m_Label;
        Ref<FImageBox> m_Arrow;

        FDelegate<FMenu&()> m_SubMenu;
        WeakRef<FMenu> m_OpenSubMenu;

        Ref<FCompoundWidget> m_CheckContainer;
        Ref<FCheckBox> m_CheckBox;
        Ref<FRadioButton> m_RadioButton;

        EMenuItemCheck m_CheckType = EMenuItemCheck::None;

    public: // - Fusion Properties -

        FUSION_PROPERTY_FORWARD(FString, Text, m_Label, Text);
        FUSION_PROPERTY_FORWARD(FName,   Icon, m_Icon,  Image);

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

        FUSION_PROPERTY_GET(FDelegate<FMenu&()>, SubMenu)
        {
            return m_SubMenu;
        }

        //! @brief Creates the menu that opens when this item is hovered or clicked. Called each time it opens.
        FUSION_PROPERTY_SET(FDelegate<FMenu&()>, SubMenu)
        {
            self.m_SubMenu = value;
            self.m_Arrow->Excluded(!value.IsBound());
            return self;
        }

    };

} // namespace Fusion
