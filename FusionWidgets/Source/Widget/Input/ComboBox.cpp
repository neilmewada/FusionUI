#include "Fusion/Widgets.h"

namespace Fusion
{
	static constexpr f32 kArrowSize = 12.0f;
	static constexpr f32 kArrowGap = 4.0f;

	FComboBox::FComboBox()
	{
		SetWidgetFlag(EWidgetFlags::Focusable, true);

		m_SelectedItemIndex = -1;

		m_TextColor.SetDefault(FColors::DarkGray);
		m_Font.SetDefault(FFont::Regular(FFont::kDefaultFamilyName, FFont::kDefaultPointSize));
		m_TextHAlign.SetDefault(EHAlign::Left);
	}

	FVec2 FComboBox::MeasureContent([[maybe_unused]] FVec2 availableSize)
	{
		f32 textWidth = 0.0f;
		f32 textHeight = 0.0f;

		Ref<FApplicationInstance> app = GetApplication();

		if (app && Font().Valid())
		{
			FFontAtlas* atlas = app->GetFontAtlas().Get();
			const f32 scale = Font().GetPointSize() / (f32)FFontAtlas::kSdfRenderSize;

			textHeight = atlas->GetScaledMetrics(Font()).LineHeight;

			// The widest option, not the selected one, so that picking an option doesn't resize the box.
			for (const FString& option : m_Options)
			{
				f32 optionWidth = 0.0f;
				for (char32_t cp : option.Codepoints())
				{
					FGlyph glyph = atlas->FindOrAddGlyph(Font(), cp);
					if (glyph.IsValid())
						optionWidth += (f32)glyph.Advance * scale;
				}
				textWidth = FMath::Max(textWidth, optionWidth);
			}
		}

		const FMargin padding = Padding();

		return m_DesiredSize = ApplyLayoutConstraints(FVec2(
			textWidth + kArrowGap + kArrowSize + padding.left + padding.right,
			FMath::Max(textHeight, kArrowSize) + padding.top + padding.bottom
		));
	}

	void FComboBox::Paint(FPainter& painter)
	{
		Super::Paint(painter);

		const FVec2 layoutSize = GetLayoutSize();
		const FMargin padding = Padding();

		const FRect arrowRect = FRect::FromSize(
			FVec2(layoutSize.width - padding.right - kArrowSize, (layoutSize.height - kArrowSize) * 0.5f),
			FVec2(kArrowSize, kArrowSize));

		thread_local const FName caretDown = "embed:/Icons/CaretDown.png";

		painter.SetBrush(FBrush::Image(caretDown, TextColor()).BrushSize(arrowRect.GetSize()));
		painter.FillRect(arrowRect);

		if (m_SelectedItemIndex >= 0 && m_SelectedItemIndex < (int)m_Options.Size())
		{
			const FRect textRect = FRect(padding.left, padding.top, arrowRect.left - kArrowGap, layoutSize.height - padding.bottom);

			painter.SetFont(Font());
			painter.SetPen(FPen(TextColor()));

			// Full height, so that only text too long for the box is cut off.
			painter.PushClip(FRect(textRect.left, 0, textRect.right, layoutSize.height), FRectangle());
			{
				painter.PushTransform(TextTransform());
				{
					painter.DrawText(textRect, m_Options[m_SelectedItemIndex], ETextWrap::None, TextHAlign(), EVAlign::Center);
				}
				painter.PopTransform();
			}
			painter.PopClip();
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
			// Not in OnKeyDown, which repeats while the key is held.
			OpenPopup();
			return FEventReply::Handled();
		}

		return FEventReply::Unhandled();
	}

	void FComboBox::OnFocusChanged(FFocusEvent& event)
	{
		SetStyleStateFlag(EStyleState::Focused, event.GotFocus());
		SetStyleStateFlag(EStyleState::FocusVisible, event.GotFocus() && event.bFromKeyboard);
	}

	void FComboBox::OnDisabled()
	{
		Super::OnDisabled();

		ClosePopup();
	}

	void FComboBox::SetParentSurfaceRecursive(Ref<FSurface> surface)
	{
		// Also runs when a parent of this widget is removed, unlike OnDetachedFromParent().
		if (surface != GetParentSurface())
			ClosePopup();

		Super::SetParentSurfaceRecursive(surface);
	}

	void FComboBox::OpenPopup()
	{
		auto app = GetApplication();
		if (!app)
			return;

		ClosePopup();

		if (m_Options.IsEmpty())
			return;

		// Longer lists scroll, instead of covering the whole window or screen.
		constexpr f32 kMaxListHeight = 300.0f;

		Ref<FPopup> popup;

		// The list draws its own background and border, so the theme's popup style would only add a frame around it.
		FAssignNew(FPopup, popup)
		.Background(FBrush())
		.Border(FPen())
		.Padding(FMargin())
		.Width(GetLayoutSize().width)
		.Child(
			FNew(FListBox)
			.Options(Options())
			.SelectedIndex(SelectedItemIndex())
			.MaxHeight(kMaxListHeight)
			.OnItemClicked(FUSION_HANDLER(this, ClosePopup))
			.OnSelectionChanged(FUSION_HANDLER(this, OnListBoxSelectionChanged))
		);

		m_Popup = popup;

		popup->Open(this);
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
		m_OnSelectionChanged.Broadcast(index);
	}
} // namespace Fusion
