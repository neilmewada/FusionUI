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
			const f32 cornerRadius = theme->Get<f32>(FHeliumTheme::CornerRadius, 0);
			const bool hasCorners = cornerRadius > 0.01f;

            FUSION_STYLE(FLabel, "FLabel", Color, Font)
	        {
	            Font = theme->Get<FFont>(BodyFont, defaultFont);
	            Color = theme->Get<FColor>(TextColor);
	        };

			FUSION_STYLE(FDecoratedBox, "Focusable", Outline, OutlineOffset)
			{
				FUSION_ON(FocusVisible)
				{
					Outline = FPen::Solid(theme->Get(FHeliumTheme::AccentColor), 2.0f);
					OutlineOffset = 1.0f;
				}
			};

			FUSION_STYLE_MIXIN(ButtonStyle, const FName& styleName, const FColor& color, const FColor& textColor)
			{
				FUSION_STYLE(FButton, styleName, Shape, Background, Border, Padding)
				{
					Extends("Focusable");

					Shape = hasCorners ? FRoundedRectangle(cornerRadius) : FRectangle();
					Background = color;
					Border = theme->Get(BorderColor);
					Padding =FMargin(10, 5, 10, 5);

					FUSION_ON(Hovered)
					{
						// Towards the text color, so that it gets lighter in a dark theme and darker in a light one.
						Background = FColor::Lerp(color, textColor, 0.12f);
					}

					FUSION_ON(Pressed, Hovered)
					{
						Background = FColor::Lerp(color, FColors::Black, 0.2f);
					}

					FUSION_ON(Disabled)
					{
						// The same for every button, so that a disabled accent button does not stand out.
						Background = FColor::Lerp(theme->Get(PanelColor), theme->Get(ButtonColor), 0.4f);
					}
				}

				const FName labelStyleName = styleName.ToString() + "/Label";

				FUSION_STYLE(FLabel, labelStyleName, Color, Font)
				{
					Color = textColor;
					Font = theme->Get<FFont>(BodyFont, defaultFont);

					FUSION_ON(Disabled)
					{
						Color = theme->Get(DisabledTextColor);
					}
				}
			};

			ButtonStyle("FButton", theme->Get(ButtonColor), theme->Get(TextColor));
			ButtonStyle("FTextButton", theme->Get(ButtonColor), theme->Get(TextColor));
			ButtonStyle("Button.Accent", theme->Get(AccentColor), theme->Get(AccentTextColor));
		});
    }

} // namespace Fusion
