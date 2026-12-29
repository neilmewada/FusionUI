#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	// ---------------------------------------------------------------
	// - ListBoxItem -

	FListBoxItem::FListBoxItem()
	{
		// Otherwise Tab would stop at every option.
		SetWidgetFlag(EWidgetFlags::Focusable, false);
	}

	void FListBoxItem::Construct()
	{
		Super::Construct();

		PropagatedStyleStates(EStyleState::All);
		StyleScopeBoundary(true);

		Child(
			FAssignNew(FLabel, m_Label)
			.SubStyle("Label")
			.HAlign(EHAlign::Left)
			.VAlign(EVAlign::Center)
		);
	}

	// ---------------------------------------------------------------
	// - ListBox -

	FListBox::FListBox()
	{
		m_SelectedIndex = -1;
	}

	void FListBox::Construct()
	{
		Super::Construct();

		StyleScopeBoundary(true);

		Child(
			FAssignNew(FScrollBox, m_ScrollBox)
			.SubStyle("ScrollBox")
			.Child(
				FAssignNew(FVerticalStack, m_ItemStack)
				.ContentHAlign(EHAlign::Fill)
			)
		);
	}

	void FListBox::OnPropertyModified(const FName& propertyName)
	{
		Super::OnPropertyModified(propertyName);

		thread_local const FName optionsProperty = "Options";
		thread_local const FName selectedIndexProperty = "SelectedIndex";

		if (propertyName == optionsProperty)
		{
			RebuildItems();
		}
		else if (propertyName == selectedIndexProperty)
		{
			UpdateSelectedItem();
		}
	}

	void FListBox::RebuildItems()
	{
		m_ItemStack->RemoveAllChildren();

		for (int i = 0; i < (int)m_Options.Size(); i++)
		{
			m_ItemStack->AddChild(
				FNew(FListBoxItem)
				.SubStyle("Item")
				.Text(m_Options[i])
				.OnClick([this, i] { HandleItemClicked(i); })
			);
		}

		UpdateSelectedItem();
	}

	void FListBox::UpdateSelectedItem()
	{
		for (int i = 0; i < m_ItemStack->GetChildCount(); i++)
		{
			if (Ref<FListBoxItem> item = CastTo<FListBoxItem>(m_ItemStack->GetChildAt(i)))
				item->SetSelected(i == m_SelectedIndex);
		}
	}

	void FListBox::HandleItemClicked(int index)
	{
		// A handler may remove this list, for example by closing the popup it is in.
		Ref<FListBox> self = this;

		if (index != m_SelectedIndex)
		{
			SelectedIndex(index);
			m_OnSelectionChanged.Broadcast(index);
		}

		m_OnItemClicked.Broadcast(index);
	}

} // namespace Fusion
