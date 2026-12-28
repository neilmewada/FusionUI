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

		return FEventReply::Handled().FocusSelf();
	}

	FEventReply FComboBox::OnMouseButtonUp(FMouseEvent& event)
	{
		return Super::OnMouseButtonUp(event);
	}

	FEventReply FComboBox::OnKeyDown(FKeyEvent& event)
	{
		return Super::OnKeyDown(event);
	}

	FEventReply FComboBox::OnKeyUp(FKeyEvent& event)
	{
		return Super::OnKeyUp(event);
	}

	void FComboBox::OnFocusChanged(FFocusEvent& event)
	{
		Super::OnFocusChanged(event);
	}

} // namespace Fusion
