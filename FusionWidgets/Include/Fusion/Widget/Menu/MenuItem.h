#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FMenu;
    
    class FUSIONWIDGETS_API FMenuItem : public FDecoratedBox
    {
        FUSION_WIDGET(FMenuItem, FDecoratedBox)
    protected:

        FMenuItem();

        void Construct() override;

        void OnAttachedToParent(Ref<FWidget> parent) override;

    public: // - Public API -


    private: // - Internal -

        WeakRef<FMenu> m_ParentMenu;

    public: // - Fusion Properties -

    };

} // namespace Fusion
