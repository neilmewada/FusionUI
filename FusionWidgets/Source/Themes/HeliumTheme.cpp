#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FHeliumTheme::FHeliumTheme(Ref<FTheme> parent) : Super(parent)
	{

	}

	void FHeliumTheme::InitStyles()
	{
		Super::InitStyles();

		MergeStyleSheet(FUSION_STYLE_SHEET
		{
			const FFont defaultFont = FFont::Regular(FFont::kDefaultFamilyName, FFont::kDefaultPointSize);
			const FFont bodyFont = theme->Get<FFont>(BodyFont, defaultFont);

			const f32 cornerRadius = theme->Get<f32>(CornerRadius, 0);
			const bool hasCorners = cornerRadius > 0.01f;
			const f32 expanderAnimDuration = 0.1f;

			// All keys are here, even the ones that no style uses yet.
			[[maybe_unused]] const FColor windowColor            = theme->Get(WindowColor);
			[[maybe_unused]] const FColor panelColor             = theme->Get(PanelColor);
			[[maybe_unused]] const FColor headerColor            = theme->Get(HeaderColor);
			[[maybe_unused]] const FColor fieldColor             = theme->Get(FieldColor);
			[[maybe_unused]] const FColor fieldBorderColor       = theme->Get(FieldBorderColor);
			[[maybe_unused]] const FColor borderColor            = theme->Get(BorderColor);
			[[maybe_unused]] const FColor buttonColor            = theme->Get(ButtonColor);
			[[maybe_unused]] const FColor popupColor             = theme->Get(PopupColor);
			[[maybe_unused]] const FColor rowHoverColor          = theme->Get(RowHoverColor);
			[[maybe_unused]] const FColor textColor              = theme->Get(TextColor);
			[[maybe_unused]] const FColor mutedTextColor         = theme->Get(MutedTextColor);
			[[maybe_unused]] const FColor disabledTextColor      = theme->Get(DisabledTextColor);
			[[maybe_unused]] const FColor accentColor            = theme->Get(AccentColor);
			[[maybe_unused]] const FColor accentTextColor        = theme->Get(AccentTextColor);
			[[maybe_unused]] const FColor inactiveSelectionColor = theme->Get(InactiveSelectionColor);

			FUSION_STYLE(FDecoratedWidget, "Window", Background)
			{
				Background = windowColor;
			}

			FUSION_STYLE(FLabel, "FLabel", Color, Font)
			{
				Font  = bodyFont;
				Color = textColor;
			}

			FUSION_STYLE(FDecoratedBox, "Focusable", Outline, OutlineOffset)
			{
				FUSION_ON(FocusVisible)
				{
					Outline       = FPen::Solid(accentColor, 2.0f);
					OutlineOffset = 1.0f;
				}
			}

			// - Buttons -

			FUSION_STYLE_MIXIN(ButtonStyle, const FName& styleName, const FColor& color, const FColor& labelColor)
			{
				FUSION_STYLE(FButton, styleName, Shape, Background, Border, Padding)
				{
					Extends("Focusable");

					Shape      = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
					Background = color;
					Border     = borderColor;
					Padding    = FMargin(10, 5, 10, 5);

					FUSION_ON(Hovered)
					{
						// Towards the label color, so that it gets lighter in a dark theme and darker in a light one.
						Background = FColor::Lerp(color, labelColor, 0.12f);
					}

					FUSION_ON(Pressed, Hovered)
					{
						Background = FColor::Lerp(color, FColors::Black, 0.2f);
					}

					FUSION_ON(Disabled)
					{
						// The same for every button, so that a disabled accent button does not stand out.
						Background = FColor::Lerp(panelColor, buttonColor, 0.4f);
					}
				}

				const FName labelStyleName = styleName.ToString() + "/Label";

				FUSION_STYLE(FLabel, labelStyleName, Color, Font)
				{
					Color = labelColor;
					Font  = bodyFont;

					FUSION_ON(Disabled)
					{
						Color = disabledTextColor;
					}
				}
			};

			FUSION_STYLE_INCLUDE(ButtonStyle, "FButton", buttonColor, textColor);
			FUSION_STYLE_INCLUDE(ButtonStyle, "FTextButton", buttonColor, textColor);
			FUSION_STYLE_INCLUDE(ButtonStyle, "Button.Accent", accentColor, accentTextColor);

			// - ScrollBox -

			// No background, border or track, because a scroll box usually sits in a panel that has its own.
			FUSION_STYLE(FScrollBox, "FScrollBox",
				ThumbBackground, ThumbHoverBackground, ThumbPressedBackground, ThumbDisabledBackground, ThumbShape,
				ScrollbarThickness, ScrollbarPadding)
			{
				ThumbBackground         = FColor::Lerp(panelColor, textColor, 0.3f);
				ThumbHoverBackground    = FColor::Lerp(panelColor, textColor, 0.5f);
				ThumbPressedBackground  = FColor::Lerp(panelColor, textColor, 0.65f);
				ThumbDisabledBackground = FColor::Lerp(panelColor, textColor, 0.1f);
				ThumbShape              = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();

				// The thickness includes the padding on both sides, so the thumb is 8 wide.
				ScrollbarThickness = 14.0f;
				ScrollbarPadding   = 3.0f;
			}

			// - Input -

			FUSION_STYLE(FTextInput, "FTextInput", Shape,
				Background, Border, Padding, Font,
				TextColor, PlaceholderColor, SelectionColor, CursorColor)
			{
				Shape            = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
				Background       = fieldColor;
				Border           = fieldBorderColor;
				Padding          = FMargin(7, 5, 7, 5);
				Font             = bodyFont;
				TextColor        = textColor;
				PlaceholderColor = mutedTextColor;
				SelectionColor   = accentColor.WithAlpha(0.45f);
				CursorColor      = textColor;

				// Before Focused, so that a focused field stays blue under the mouse.
				FUSION_ON(Hovered)
				{
					Border = FColor::Lerp(fieldBorderColor, textColor, 0.3f);
				}

				FUSION_ON(Focused)
				{
					Border = accentColor;
				}

				FUSION_ON(Disabled)
				{
					Background       = FColor::Lerp(panelColor, fieldColor, 0.4f);
					Border           = FColor::Lerp(panelColor, fieldBorderColor, 0.5f);
					TextColor        = disabledTextColor;
					PlaceholderColor = disabledTextColor;
				}
			}

			// - Expander Box -

			// No background or border: it is a header strip with the content directly on the panel.
			FUSION_STYLE(FExpanderBox, "FExpanderBox", ExpandedAmount)
			{
				ExpandedAmount = 0.0f;

				Transition(ExpandedAmount, FTransition::MakeTween(expanderAnimDuration));

				FUSION_ON(Expanded)
				{
					ExpandedAmount = 1.0f;
				}
			}

			FUSION_STYLE(FButton, "FExpanderBox/Header", Background, Shape, Padding, OutlineOffset)
			{
				Extends("Focusable");

				Background = headerColor;
				Shape      = FRectangle();
				Padding    = FMargin(8, 5, 8, 5);

				FUSION_ON(Hovered)
				{
					Background = FColor::Lerp(headerColor, textColor, 0.12f);
				}

				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor::Lerp(headerColor, FColors::Black, 0.2f);
				}

				FUSION_ON(FocusVisible)
				{
					// Inside the header, because it usually touches its neighbors and the panel's edges.
					OutlineOffset = -2.0f;
				}
			}

			FUSION_STYLE(FDecoratedBox, "FExpanderBox/Header/Chevron", Background, Transform)
			{
				Background = FBrush("embed:/Icons/CaretDown.png", textColor);
				Transform  = FAffineTransform::RotationDegrees(-90);

				Transition(Transform, FTransition::MakeTween(expanderAnimDuration));

				FUSION_ON(Expanded)
				{
					Transform = FAffineTransform::RotationDegrees(0);
				}
			}

			FUSION_STYLE(FDecoratedBox, "FExpanderBox/Content", Padding)
			{
				Padding = FMargin(8, 8, 8, 8);
			}
		});
	}

} // namespace Fusion
