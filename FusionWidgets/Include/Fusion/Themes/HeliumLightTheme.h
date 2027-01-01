#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    class FUSIONWIDGETS_API FHeliumLightTheme : public FHeliumTheme
    {
        FUSION_CLASS(FHeliumLightTheme, FHeliumTheme)
    public:

        FHeliumLightTheme(Ref<FTheme> parent = nullptr);

    protected:

        void InitVariables() override;

    };

} // namespace Fusion
