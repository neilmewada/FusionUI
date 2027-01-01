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

        // - Tokens -

        static constexpr FStringView Text = "Text";

    protected:

        void InitVariables() override = 0;

        void InitStyles() override;

    };

} // namespace Fusion
