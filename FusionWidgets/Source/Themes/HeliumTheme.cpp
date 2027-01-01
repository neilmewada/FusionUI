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
			[[maybe_unused]] const FColor destructiveColor       = theme->Get(DestructiveColor);
			[[maybe_unused]] const FColor inactiveSelectionColor = theme->Get(InactiveSelectionColor);

			// - Window -

			FUSION_STYLE_MIXIN(WindowStyle, const FName& styleName)
			{
				FUSION_STYLE(FDecoratedWidget, styleName, Background)
				{
					Background = windowColor;
				}

				// Only visible when the window has no native title bar.
				const FName titleBarStyleName = styleName.ToString() + "/TitleBar";

				FUSION_STYLE(FTitleBar, titleBarStyleName, Background)
				{
					Background = windowColor;
				}

				const FName titleStyleName = styleName.ToString() + "/TitleBar/Title";

				FUSION_STYLE(FLabel, titleStyleName, Color, Font)
				{
					Color = textColor;
					Font  = bodyFont;
				}
			};

			FUSION_STYLE_INCLUDE(WindowStyle, "FWindow");
			FUSION_STYLE_INCLUDE(WindowStyle, "Window"); // For a main widget that is not an FWindow.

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
				// Multiplied, so that it is always darker than the button. Just mixing in the border color gives a blue button a pale edge in a light theme.
				const FColor edgeColor = FColor(color.r * borderColor.r, color.g * borderColor.g, color.b * borderColor.b, color.a);

				FUSION_STYLE(FButton, styleName, Shape, Background, Border, Padding)
				{
					Extends("Focusable");

					Shape      = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
					Background = color;
					Border     = FColor::Lerp(color, edgeColor, 0.55f);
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
						Border	   = FColor::Lerp(panelColor, borderColor, 0.6f);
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
			FUSION_STYLE_INCLUDE(ButtonStyle, "Button.Destructive", destructiveColor, accentTextColor);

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

			// - Check Box -

			// The mark is blue, not the box. A blue box would disappear in a hovered menu item.
			FUSION_STYLE(FCheckBox, "FCheckBox", Shape, Background, Border, Padding, CheckMarkColor)
			{
				Extends("Focusable");

				Shape          = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
				Background     = fieldColor;
				Border         = fieldBorderColor;
				Padding        = FMargin(3, 3, 3, 3); // Around a mark of 10, so the box is 16 wide.
				CheckMarkColor = accentColor;

				FUSION_ON(Hovered)
				{
					Border = mutedTextColor;
				}

				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor::Lerp(fieldColor, textColor, 0.12f);
				}

				FUSION_ON(Disabled)
				{
					Background     = FColor::Lerp(panelColor, fieldColor, 0.4f);
					Border         = FColor::Lerp(panelColor, fieldBorderColor, 0.5f);
					CheckMarkColor = disabledTextColor;
				}
			}

			// - Radio Button -

			FUSION_STYLE(FRadioButton, "FRadioButton", Shape, Padding, DotColor)
			{
				Extends("FCheckBox");

				Shape    = FCircle();
				Padding  = FMargin(4, 4, 4, 4); // Around a dot of 8, so it is as large as a check box.
				DotColor = accentColor;

				FUSION_ON(Disabled)
				{
					DotColor = disabledTextColor;
				}
			}

			// The box and the circle inside the labeled versions use the styles above.
			FUSION_STYLE_MIXIN(ToggleLabelStyle, const FName& styleName)
			{
				FUSION_STYLE(FLabel, styleName, Color, Font)
				{
					Color = textColor;
					Font  = bodyFont;

					FUSION_ON(Disabled)
					{
						Color = disabledTextColor;
					}
				}
			};

			FUSION_STYLE_INCLUDE(ToggleLabelStyle, "FLabeledCheckBox/Label");
			FUSION_STYLE_INCLUDE(ToggleLabelStyle, "FLabeledRadioButton/Label");

			// - Combo Box -

			// Looks like a text field, not like a button.
			FUSION_STYLE(FComboBox, "FComboBox", Shape, Background, Border, Padding, TextColor, Font)
			{
				Extends("Focusable");

				Shape      = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
				Background = fieldColor;
				Border     = fieldBorderColor;
				Padding    = FMargin(7, 5, 7, 5);
				TextColor  = textColor; // Also the arrow.
				Font       = bodyFont;

				FUSION_ON(Hovered)
				{
					Border = FColor::Lerp(fieldBorderColor, textColor, 0.3f);
				}

				FUSION_ON(Disabled)
				{
					Background = FColor::Lerp(panelColor, fieldColor, 0.4f);
					Border     = FColor::Lerp(panelColor, fieldBorderColor, 0.5f);
					TextColor  = disabledTextColor;
				}
			}

			// - List Box -

			// Also the dropdown of a combo box, so it has the same colors. Square, so that the rows fit into the corners.
			FUSION_STYLE(FListBox, "FListBox", Shape, Background, Border, Padding)
			{
				Shape      = FRectangle();
				Background = fieldColor;
				Border     = fieldBorderColor;
				Padding    = FMargin(1, 1, 1, 1);
			}

			FUSION_STYLE(FScrollBox, "FListBox/ScrollBox", ContentPadding)
			{
				Extends("FScrollBox");

				// Or the outline of the selected row would be cut off at the edges.
				ContentPadding = FMargin(1, 1, 1, 1);
			}

			FUSION_STYLE(FListBoxItem, "FListBox/ScrollBox/Item", Background, Border, Shape, Padding)
			{
				Background = FColors::Clear;
				Shape      = FRectangle();
				Padding    = FMargin(5, 3, 5, 3); // Lines the text up with the text of the combo box.

				// Only an outline, because the blue fill follows the mouse.
				FUSION_ON(Selected)
				{
					Border = FColor::Lerp(fieldColor, textColor, 0.4f);
				}

				FUSION_ON(Hovered)
				{
					Background = accentColor;
				}
			}

			FUSION_STYLE(FLabel, "FListBox/ScrollBox/Item/Label", Color, Font)
			{
				Color = textColor;
				Font  = bodyFont;

				FUSION_ON(Hovered)
				{
					Color = accentTextColor;
				}

				FUSION_ON(Disabled)
				{
					Color = disabledTextColor;
				}
			}

			// - Popup -

			// Looks like a panel, because it usually holds buttons. On the popup color, they would have the same color as the popup.
			FUSION_STYLE(FPopup, "FPopup", Shape, Background, Border, Padding)
			{
				Shape      = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
				Background = panelColor;
				Border     = borderColor;
				Padding    = FMargin(8, 8, 8, 8);
			}

			// - Menu -

			FUSION_STYLE(FMenu, "FMenu", Shape, Background, Border, Padding)
			{
				Shape      = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
				Background = popupColor;
				Border     = borderColor;
				Padding    = FMargin(1, 4, 1, 4); // Keeps the items off the border and the round corners.
			}

			FUSION_STYLE(FMenuItem, "FMenuItem", Background, Shape, Padding)
			{
				Background = FColors::Clear;
				Shape      = FRectangle();
				Padding    = FMargin(12, 4, 12, 4);

				// The submenu is open. Before Hovered, so that the item is blue while the mouse is on it.
				FUSION_ON(Expanded)
				{
					Background = FColor::Lerp(popupColor, textColor, 0.12f);
				}

				FUSION_ON(Hovered)
				{
					Background = accentColor;
				}

				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor::Lerp(accentColor, FColors::Black, 0.2f);
				}

				FUSION_ON(Disabled)
				{
					Background = FColors::Clear;
				}
			}

			FUSION_STYLE(FLabel, "FMenuItem/Label", Color, Font)
			{
				Color = textColor;
				Font  = bodyFont;

				FUSION_ON(Hovered)
				{
					Color = accentTextColor;
				}

				FUSION_ON(Disabled)
				{
					Color = disabledTextColor;
				}
			}

			FUSION_STYLE(FImageBox, "FMenuItem/Arrow", Tint)
			{
				Tint = textColor;

				FUSION_ON(Hovered)
				{
					Tint = accentTextColor;
				}

				FUSION_ON(Disabled)
				{
					Tint = disabledTextColor;
				}
			}

			FUSION_STYLE(FMenuSection, "FMenuSection", Padding)
			{
				Padding = FMargin(12, 4, 12, 4);
			}

			FUSION_STYLE(FLabel, "FMenuSection/Label", Color, Font)
			{
				Color = mutedTextColor;
				Font  = FFont(bodyFont).PointSize(bodyFont.GetPointSize() - 2).Weight(EFontWeight::Bold);
			}

			FUSION_STYLE(FDecoratedBox, "FMenuSection/Line", Background)
			{
				Background = FColor::Lerp(popupColor, textColor, 0.3f);
			}

			// - Split Box -

			FUSION_STYLE(FSplitBox, "FSplitBox", SplitterColor, SplitterHoverColor)
			{
				SplitterColor      = windowColor;
				SplitterHoverColor = FColor::Lerp(panelColor, textColor, 0.3f);
			}

			// - Tree View -

			FUSION_STYLE(FTreeView, "FTreeView",
				RowIndentWidth, RowLeftPadding, RowChevronSize, RowChevronGap, RowIconWidth, RowIconGap)
			{
				RowIndentWidth = 14.0f;
				RowLeftPadding = 10.0f; // As much as the header's texts.
				RowChevronSize = 12.0f;
				RowChevronGap  = 5.0f;
				RowIconWidth   = 16.0f;
				RowIconGap     = 6.0f;
			}

			FUSION_STYLE(FTreeViewHeader, "FTreeView/Header", Background)
			{
				Background = headerColor;
			}

			const FColor treeRowColor       = FColor::Lerp(fieldColor, panelColor, 0.3f);
			const FColor treeRowStripeColor = FColor::Lerp(fieldColor, panelColor, 0.5f);

			FUSION_STYLE(FSplitBox, "FTreeView/Header/Splitter", SplitterColor)
			{
				Extends("FSplitBox");

				SplitterColor = treeRowStripeColor;
			}

			FUSION_STYLE(FScrollBox, "FTreeView/ScrollBox", Background)
			{
				Extends("FScrollBox");

				Background = treeRowColor; // For the empty space below the last row.
			}

			FUSION_STYLE_MIXIN(TreeRowStyle, const FName& styleName, const FColor& color)
			{
				FUSION_STYLE(FTreeViewRow, styleName, Background, TextColor, Font,
					ChevronColor, ChevronHoverColor, ChevronPressedColor)
				{
					Background          = color;
					TextColor           = textColor;
					Font                = bodyFont;
					ChevronColor        = mutedTextColor;
					ChevronHoverColor   = textColor;
					ChevronPressedColor = mutedTextColor;

					// Before Selected, so that the selected row keeps its color under the mouse.
					FUSION_ON(Hovered)
					{
						Background = rowHoverColor;
					}

					FUSION_ON(Selected)
					{
						Background = inactiveSelectionColor;
					}

					FUSION_ON(Selected, Focused)
					{
						Background          = accentColor;
						TextColor           = accentTextColor;
						ChevronColor        = accentTextColor;
						ChevronHoverColor   = accentTextColor;
						ChevronPressedColor = accentTextColor;
					}
				}
			};

			// The tree switches between the two, which makes the stripes.
			FUSION_STYLE_INCLUDE(TreeRowStyle, "FTreeView/ScrollBox/Content/Row", treeRowColor);
			FUSION_STYLE_INCLUDE(TreeRowStyle, "FTreeView/ScrollBox/Content/RowAlternate", treeRowStripeColor);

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

			FUSION_STYLE(FDecoratedBox, "FExpanderBox/Content", Padding, Background)
			{
				Background = panelColor;
				Padding	   = FMargin(8, 8, 8, 8);
			}
		});
	}

} // namespace Fusion
