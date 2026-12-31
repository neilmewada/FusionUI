#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FMenuItem::FMenuItem()
	{
		
	}

	void FMenuItem::Construct()
	{
		Super::Construct();

		StyleScopeBoundary(true);

		Child(
			FNew(FHorizontalStack)
			.HAlign(EHAlign::Fill)
			.ContentVAlign(EVAlign::Center)
			.Spacing(8)
			// A press on one part and a release on another must be a click on the item, so only the check gets the mouse.
			.SelfHitTestEnabled(false)
			(
				FAssignNew(FCompoundWidget, m_CheckContainer)
				.SelfHitTestEnabled(false)
				.Excluded(true),

				FAssignNew(FImageBox, m_Icon)
				.SubStyle("Icon")
				.Width(16)
				.Height(16)
				.SelfHitTestEnabled(false)
				.Excluded(true),

				FAssignNew(FLabel, m_Label)
				.SubStyle("Label")
				.SelfHitTestEnabled(false)
			)
		);
	}

	void FMenuItem::OnClicked()
	{
		Super::OnClicked();

		// Before the OnClick handlers run, so that they can open another popup.
		GetApplication()->GetPopupManager()->ClosePopup();
	}

	void FMenuItem::SetParentSurfaceRecursive(Ref<FSurface> surface)
	{
		Super::SetParentSurfaceRecursive(surface);

		if (!surface)
			return;

		// Not in OnAttachedToParent, because the item's parent can be added to the menu later.
		for (Ref<FWidget> widget = GetParentWidget(); widget; widget = widget->GetParentWidget())
		{
			if (Ref<FMenu> menu = widget->Cast<FMenu>())
			{
				m_ParentMenu = menu;
				break;
			}
		}

		RefreshCheck();
	}

	void FMenuItem::RefreshCheck()
	{
		const bool checked = m_IsChecked.IsBound() && m_IsChecked();

		if (m_CheckBox)
			m_CheckBox->Checked(checked);
		else if (m_RadioButton)
			m_RadioButton->Checked(checked);
	}

	void FMenuItem::OnCheckClicked()
	{
		m_OnClick.Broadcast(this);

		// Checking one radio button unchecks another one, so all items are asked.
		if (Ref<FMenu> menu = m_ParentMenu.Lock())
			menu->RefreshChecks();
		else
			RefreshCheck();
	}

	void FMenuItem::ChangeCheckType(EMenuItemCheck checkType)
	{
		if (m_CheckType == checkType)
			return;

		if (m_CheckBox.IsValid())
		{
			m_CheckBox->DetachFromParent();
			m_CheckBox = nullptr;
		}

		if (m_RadioButton.IsValid())
		{
			m_RadioButton->DetachFromParent();
			m_RadioButton = nullptr;
		}

		m_CheckType = checkType;

		if (m_CheckType == EMenuItemCheck::CheckBox)
		{
			m_CheckContainer->Child(
				FAssignNew(FCheckBox, m_CheckBox)
				.Focusable(false)
				.OnClick(FUSION_HANDLER(this, OnCheckClicked))
			);
		}
		else if (m_CheckType == EMenuItemCheck::Radio)
		{
			m_CheckContainer->Child(
				FAssignNew(FRadioButton, m_RadioButton)
				.Focusable(false)
				.OnClick(FUSION_HANDLER(this, OnCheckClicked))
			);
		}

		UpdateSpace();
		RefreshCheck();
		AlignMenu();
	}

	void FMenuItem::ChangeIcon(FName icon)
	{
		m_Icon->Image(icon);

		UpdateSpace();
		AlignMenu();
	}

	void FMenuItem::ReserveSpace(bool forCheck, bool forIcon)
	{
		m_ReserveCheckSpace = forCheck;
		m_ReserveIconSpace = forIcon;

		UpdateSpace();
	}

	void FMenuItem::UpdateSpace()
	{
		// A hidden check box is always as wide as the theme's real ones.
		if (m_ReserveCheckSpace && !m_CheckContainer->GetChild())
			m_CheckContainer->Child(FNew(FCheckBox).Visible(false));

		m_CheckContainer->Excluded(m_CheckType == EMenuItemCheck::None && !m_ReserveCheckSpace);
		m_Icon->Excluded(!Icon().IsValid() && !m_ReserveIconSpace);
	}

	void FMenuItem::AlignMenu()
	{
		// Before the menu opens there is nothing to do, because it lines up its items when it does.
		if (Ref<FMenu> menu = m_ParentMenu.Lock())
			menu->AlignItems();
	}

} // namespace Fusion
