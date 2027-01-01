#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    FHeliumLightTheme::FHeliumLightTheme(Ref<FTheme> parent) : Super(parent)
    {
	    
    }

    void FHeliumLightTheme::InitVariables()
    {
        // Not Super, where this function is pure virtual.
        FTheme::InitVariables();

		Set(WindowColor, FColor::RGBHex(0xC4C4C4));
		Set(PanelColor, FColor::RGBHex(0xEBEBEB));
		Set(HeaderColor, FColor::RGBHex(0xDADADA));
		Set(FieldColor, FColor::RGBHex(0xFFFFFF));
		Set(BorderColor, FColor::RGBHex(0xA5A5A5));
		Set(FieldBorderColor, FColor::RGBHex(0xB0B0B0));
		Set(ButtonColor, FColor::RGBHex(0xD3D3D3));
		Set(PopupColor, FColor::RGBHex(0xF6F6F6));
		Set(RowHoverColor, FColor::RGBHex(0xDEDEDE));
		Set(TextColor, FColor::RGBHex(0x1C1C1C));
		Set(MutedTextColor, FColor::RGBHex(0x555555));
		Set(DisabledTextColor, FColor::RGBHex(0x9A9A9A));
		Set(AccentColor, FColor::RGBHex(0x0068D1));
		Set(AccentTextColor, FColor::RGBHex(0xFFFFFF));
		Set(DestructiveColor, FColor::RGBHex(0xC42B2B));
		Set(InactiveSelectionColor, FColor::RGBHex(0xB3C7DC));

		Set(BodyFont, FFont::Regular(FFont::kDefaultFamilyName, 12));
		Set(CornerRadius, 4.0f);
    }

} // namespace Fusion
