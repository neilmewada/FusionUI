#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    class FUSIONWIDGETS_API FHeliumDarkTheme : public FHeliumTheme
    {
        FUSION_CLASS(FHeliumDarkTheme, FHeliumTheme)
    public:

        FHeliumDarkTheme(Ref<FTheme> parent = nullptr);

    protected:

        void InitVariables() override;

    };

} // namespace Fusion
