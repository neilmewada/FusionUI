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

        void OnAttachedToParent(Ref<FWidget> parent) override;

    public: // - Public API -


    private: // - Internal -

        void ChangeCheckType(EMenuItemCheck checkType);

        WeakRef<FMenu> m_ParentMenu;

        Ref<FImageBox> m_Icon;
        Ref<FLabel> m_Label;

        Ref<FCompoundWidget> m_CheckContainer;
        Ref<FCheckBox> m_CheckBox;
        Ref<FRadioButton> m_RadioButton;

        EMenuItemCheck m_CheckType = EMenuItemCheck::None;

    public: // - Fusion Properties -

        FUSION_PROPERTY_FORWARD(FString, Text, m_Label, Text);
        FUSION_PROPERTY_FORWARD(FName, Icon, m_Icon, Image);

        FUSION_PROPERTY_SET(EMenuItemCheck, CheckType)
        {
            self.ChangeCheckType(value);
            return self;
        }

    };

} // namespace Fusion
