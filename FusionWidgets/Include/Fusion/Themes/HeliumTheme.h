#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    class FUSIONWIDGETS_API FHeliumTheme : public FTheme
    {
        FUSION_CLASS(FHeliumTheme, FTheme)
    public:

        FHeliumTheme(Ref<FTheme> parent = nullptr);

        // - Keys -

        static constexpr TThemeKey<FColor> WindowColor              { "WindowColor" };
        static constexpr TThemeKey<FColor> PanelColor               { "PanelColor" };
        static constexpr TThemeKey<FColor> HeaderColor              { "HeaderColor" };
        static constexpr TThemeKey<FColor> FieldColor               { "FieldColor" };
        static constexpr TThemeKey<FColor> FieldBorderColor         { "FieldBorderColor" };
        static constexpr TThemeKey<FColor> BorderColor              { "BorderColor" };
        static constexpr TThemeKey<FColor> ButtonColor              { "ButtonColor" };
        static constexpr TThemeKey<FColor> PopupColor               { "PopupColor" };
        static constexpr TThemeKey<FColor> RowHoverColor            { "RowHoverColor" };
        static constexpr TThemeKey<FColor> TextColor                { "TextColor" };
        static constexpr TThemeKey<FColor> MutedTextColor           { "MutedTextColor" };
        static constexpr TThemeKey<FColor> DisabledTextColor        { "DisabledTextColor" };
        static constexpr TThemeKey<FColor> AccentColor              { "AccentColor" };
        static constexpr TThemeKey<FColor> AccentTextColor          { "AccentTextColor" };
        static constexpr TThemeKey<FColor> DestructiveColor         { "DestructiveColor" };
        static constexpr TThemeKey<FColor> InactiveSelectionColor   { "InactiveSelectionColor" };

        static constexpr TThemeKey<FFont>  BodyFont                 { "BodyFont" };
        static constexpr TThemeKey<f32>    CornerRadius             { "CornerRadius" };

    protected:

        void InitVariables() override = 0;

        void InitStyles() override;

    };

} // namespace Fusion
