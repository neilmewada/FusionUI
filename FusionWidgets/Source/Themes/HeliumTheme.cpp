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

			const FColor windowColor = theme->Get(WindowColor);
			const FColor panelColor = theme->Get(PanelColor);
			const FColor borderColor = theme->Get(BorderColor);
			const FColor buttonColor = theme->Get(ButtonColor);
			const FColor textColor = theme->Get(TextColor);
			const FColor disabledTextColor = theme->Get(DisabledTextColor);
			const FColor accentColor = theme->Get(AccentColor);
			const FColor accentTextColor = theme->Get(AccentTextColor);

			FUSION_STYLE(FDecoratedWidget, "Window", Background)
			{
				Background = windowColor;
			}

            FUSION_STYLE(FLabel, "FLabel", Color, Font)
	        {
	            Font = bodyFont;
	            Color = textColor;
	        };

			FUSION_STYLE(FDecoratedBox, "Focusable", Outline, OutlineOffset)
			{
				FUSION_ON(FocusVisible)
				{
					Outline = FPen::Solid(accentColor, 2.0f);
					OutlineOffset = 1.0f;
				}
			};

			// - Buttons -

			FUSION_STYLE_MIXIN(ButtonStyle, const FName& styleName, const FColor& color, const FColor& labelColor)
			{
				FUSION_STYLE(FButton, styleName, Shape, Background, Border, Padding)
				{
					Extends("Focusable");

					Shape = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
					Background = color;
					Border = borderColor;
					Padding = FMargin(10, 5, 10, 5);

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
					Font = bodyFont;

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
				ThumbBackground = FColor::Lerp(panelColor, textColor, 0.3f);
				ThumbHoverBackground = FColor::Lerp(panelColor, textColor, 0.5f);
				ThumbPressedBackground = FColor::Lerp(panelColor, textColor, 0.65f);
				ThumbDisabledBackground = FColor::Lerp(panelColor, textColor, 0.1f);
				ThumbShape = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();

				// The thickness includes the padding on both sides, so the thumb is 8 wide.
				ScrollbarThickness = 14.0f;
				ScrollbarPadding = 3.0f;
			}
		});
    }

} // namespace Fusion
