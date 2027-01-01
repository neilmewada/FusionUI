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

		// For the label and the arrow, which change color with the background.
		PropagatedStyleStates(EStyleState::Hovered);
		StyleScopeBoundary(true);

		Child(
			FNew(FHorizontalStack)
			.PropagatedStyleStates(EStyleState::Hovered)
			.HAlign(EHAlign::Fill)
			.ContentVAlign(EVAlign::Center)
			.Spacing(8)
			(
				FAssignNew(FCompoundWidget, m_CheckContainer)
				.Excluded(true),

				FAssignNew(FImageBox, m_Icon)
				.SubStyle("Icon")
				.Width(16)
				.Height(16)
				.Excluded(true),

				FAssignNew(FLabel, m_Label)
				.SubStyle("Label")
				.FillRatio(1.0f),

				FAssignNew(FImageBox, m_Arrow)
				.Image("embed:/Icons/CaretRight.png")
				.SubStyle("Arrow")
				.Width(10)
				.Height(10)
				.Excluded(true)
			)
		);
	}

	void FMenuItem::OnClicked()
	{
		Super::OnClicked();

		if (m_SubMenu.IsBound())
		{
			OpenSubMenu();
			return;
		}

		// Before the OnClick handlers run, so that they can open another popup.
		GetApplication()->GetPopupManager()->ClosePopup();
	}

	void FMenuItem::OnMouseEnter(FMouseEvent& event)
	{
		Super::OnMouseEnter(event);

		if (Ref<FMenu> menu = FindMenu())
			menu->SetHoveredItem(this);
	}

	void FMenuItem::OnMouseLeave(FMouseEvent& event)
	{
		Super::OnMouseLeave(event);

		if (Ref<FMenu> menu = FindMenu())
			menu->SetHoveredItem(nullptr);
	}

	Ref<FMenu> FMenuItem::FindMenu() const
	{
		for (Ref<FWidget> widget = GetParentWidget(); widget; widget = widget->GetParentWidget())
		{
			if (Ref<FMenu> menu = widget->Cast<FMenu>())
				return menu;
		}

		return nullptr;
	}

	void FMenuItem::OpenSubMenu()
	{
		if (!m_SubMenu.IsBound())
			return;

		if (Ref<FMenu> openSubMenu = m_OpenSubMenu.Lock(); openSubMenu && openSubMenu->IsOpen())
			return;

		GetApplication()->GetPopupManager()->CloseChildPopups(GetParentSurface());

		Ref<FMenu> subMenu = &m_SubMenu();
		subMenu->Placement(EPopupPlacement::Right);
		subMenu->OnClosed(FUSION_HANDLER(this, OnSubMenuClosed));

		if (!subMenu->Open(this))
			return;

		m_OpenSubMenu = subMenu;
		SetStyleStateFlag(EStyleState::Expanded, true);
	}

	void FMenuItem::OnSubMenuClosed(FPopup* popup)
	{
		// Closing takes until the end of the frame, so a new submenu may already be open.
		if (m_OpenSubMenu.Lock().Get() != popup)
			return;

		m_OpenSubMenu = nullptr;
		SetStyleStateFlag(EStyleState::Expanded, false);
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
		if (Ref<FMenu> menu = FindMenu())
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

		RefreshCheck();
	}

	void FMenuItem::ReserveSpace(bool forCheck, bool forIcon)
	{
		// A hidden check box is always as wide as the theme's real ones.
		if (forCheck && !m_CheckContainer->GetChild())
			m_CheckContainer->Child(FNew(FCheckBox).Visible(false));

		m_CheckContainer->Excluded(!forCheck);
		m_Icon->Excluded(!forIcon);
	}

} // namespace Fusion
