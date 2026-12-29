#include "Fusion/Widgets.h"

namespace Fusion
{

	FComboBox::FComboBox()
	{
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
			FRect textRect = FRect(0, 0, layoutSize.width, layoutSize.height);
			textRect.right -= 5.0f;

			painter.SetFont(Font());
			painter.SetPen(FPen(TextColor()));

			painter.DrawText(textRect, m_Options[m_SelectedItemIndex], ETextWrap::None, EHAlign::Center, EVAlign::Center);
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
		auto application = GetApplication();
		FUSION_ASSERT_THROW(application.IsValid(), FException, "Application Instance not found!");

		FPopupOptions options;
		options.Anchor = GetGlobalTransform().TransformAABB(FRect(FVec2(), GetLayoutSize()));
		options.Size = FVec2(options.Anchor.GetSize().width, 0);
		options.AcceptsKeyboard = false;

		Ref<FComboBoxPopup> popupContent;

		FAssignNew(FComboBoxPopup, popupContent)
		.Owner(this);

		application->GetPopupManager()->OpenPopup(GetParentSurface(), popupContent, options);
		
		m_SelectionPopup = popupContent;
	}

	void FComboBox::ClosePopup()
	{
		if (Ref<FComboBoxPopup> popup = m_SelectionPopup.Lock())
		{
			popup->Close();
		}

		m_SelectionPopup = nullptr;
	}

} // namespace Fusion
