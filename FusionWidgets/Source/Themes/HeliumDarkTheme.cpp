#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    FHeliumDarkTheme::FHeliumDarkTheme(Ref<FTheme> parent) : Super(parent)
    {
	    
    }

    void FHeliumDarkTheme::InitVariables()
    {
        // Not Super, where this function is pure virtual.
        FTheme::InitVariables();

		Set(WindowColor, FColor::RGBHex(0x151515));
		Set(PanelColor, FColor::RGBHex(0x242424));
		Set(HeaderColor, FColor::RGBHex(0x2F2F2F));
		Set(FieldColor, FColor::RGBHex(0x0F0F0F));
		Set(BorderColor, FColor::RGBHex(0x0C0C0C));
		Set(FieldBorderColor, FColor::RGBHex(0x383838));
		Set(ButtonColor, FColor::RGBHex(0x383838));
		Set(PopupColor, FColor::RGBHex(0x383838));
		Set(RowHoverColor, FColor::RGBHex(0x333333));
		Set(TextColor, FColor::RGBHex(0xCDCDCD));
		Set(MutedTextColor, FColor::RGBHex(0x9B9B9B));
		Set(DisabledTextColor, FColor::RGBHex(0x5F5F5F));
		Set(AccentColor, FColor::RGBHex(0x0070E0));
		Set(AccentTextColor, FColor::RGBHex(0xFFFFFF));
		Set(DestructiveColor, FColor::RGBHex(0xBF2626));
		Set(InactiveSelectionColor, FColor::RGBHex(0x40576F));

		Set(BodyFont, FFont::Regular(FFont::kDefaultFamilyName, 12));
		Set(CornerRadius, 4.0f);
    }

} // namespace Fusion
