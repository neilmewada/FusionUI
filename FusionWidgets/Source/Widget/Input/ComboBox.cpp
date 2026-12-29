#include "Fusion/Widgets.h"

namespace Fusion
{

	FComboBox::FComboBox()
	{
		SetWidgetFlag(EWidgetFlags::Focusable, true);

		m_TextHAlign = EHAlign::Center;

		m_SelectedItemIndex = -1;
		m_TextColor = FColors::DarkGray;
		m_Options = {
			"Item 0",
			"Item 1",
			"Item 2"
		};
	}

	void FComboBox::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		if (m_SelectedItemIndex >= 0 && m_SelectedItemIndex < (int)m_Options.Size())
		{
			FVec2 layoutSize = GetLayoutSize();
			FMargin padding = Padding();
			FRect textRect = FRect(padding.left, padding.top, layoutSize.width - padding.right, layoutSize.height - padding.bottom);
			textRect.right -= 5.0f;

			painter.SetFont(Font());
			painter.SetPen(FPen(TextColor()));

			painter.DrawText(textRect, m_Options[m_SelectedItemIndex], ETextWrap::None, TextHAlign(), EVAlign::Center);
		}
	}

	void FComboBox::OnMouseEnter(FMouseEvent& event)
	{
		Super::OnMouseEnter(event);

		if (Enabled())
		{
			SetStyleStateFlag(EStyleState::Hovered, true);
		}
	}

	void FComboBox::OnMouseLeave(FMouseEvent& event)
	{
		Super::OnMouseLeave(event);

		SetStyleStateFlag(EStyleState::Hovered, false);
	}

	FEventReply FComboBox::OnMouseButtonDown(FMouseEvent& event)
	{
		if (!Enabled())
			return FEventReply::Unhandled();

		if (event.IsLeftButton() || event.IsRightButton())
		{
			SetStyleStateFlag(EStyleState::Pressed, true);
		}

		if (event.IsLeftButton())
		{
			OpenPopup();
		}

		return FEventReply::Handled().FocusSelf();
	}

	FEventReply FComboBox::OnMouseButtonUp(FMouseEvent& event)
	{
		if (!Enabled())
		{
			SetStyleStateFlag(EStyleState::Pressed | EStyleState::Hovered, false);

			return FEventReply::Unhandled();
		}

		if (event.IsLeftButton() || event.IsRightButton())
		{
			SetStyleStateFlag(EStyleState::Pressed, false);
		}
		return FEventReply::Handled();
	}

	FEventReply FComboBox::OnKeyDown(FKeyEvent& event)
	{
		if (!Enabled())
			return FEventReply::Unhandled();

		if (event.Key == EKeyCode::Space || event.Key == EKeyCode::Return || event.Key == EKeyCode::KeypadEnter)
		{
			SetStyleStateFlag(EStyleState::Pressed | EStyleState::Hovered, true);
			return FEventReply::Handled();
		}

		if (event.Key == EKeyCode::Tab)
		{
			bool shift = FEnumHasFlag(event.Modifiers, EKeyModifier::Shift);
			return shift ? FEventReply::Handled().FocusPrev() : FEventReply::Handled().FocusNext();
		}

		return FEventReply::Unhandled();
	}

	FEventReply FComboBox::OnKeyUp(FKeyEvent& event)
	{
		if (!Enabled())
			return FEventReply::Unhandled();

		if (event.Key == EKeyCode::Space || event.Key == EKeyCode::Return || event.Key == EKeyCode::KeypadEnter)
		{
			SetStyleStateFlag(EStyleState::Pressed | EStyleState::Hovered, false);
			return FEventReply::Handled();
		}

		return FEventReply::Unhandled();
	}

	void FComboBox::OnFocusChanged(FFocusEvent& event)
	{
		SetStyleStateFlag(EStyleState::Focused, event.GotFocus());
		SetStyleStateFlag(EStyleState::FocusVisible, event.GotFocus() && event.bFromKeyboard);
	}

	void FComboBox::OpenPopup()
	{
		auto app = GetApplication();
		if (!app)
			return;

		ClosePopup();

		Ref<FPopup> popup;

		FAssignNew(FPopup, popup)
		.Child(
			FNew(FListBox)
			.Options(Options())
			.SelectedIndex(SelectedItemIndex())
			.OnItemClicked(FUSION_HANDLER(this, ClosePopup))
			.OnSelectionChanged(FUSION_HANDLER(this, OnListBoxSelectionChanged))
		);

		m_Popup = popup;

		app->OpenPopup(GetParentSurface(), popup, FPopupOptions{
			.Anchor = GetGlobalTransform().TransformAABB(FRect(FVec2(), GetLayoutSize())),
			.Size = FVec2(GetLayoutSize().width, 0),
		});
	}

	void FComboBox::ClosePopup()
	{
		if (Ref<FPopup> curPopup = m_Popup.Lock())
		{
			curPopup->Close();
		}
		m_Popup = nullptr;
	}

	void FComboBox::OnListBoxSelectionChanged(int index)
	{
		SelectedItemIndex(index);
	}
} // namespace Fusion
