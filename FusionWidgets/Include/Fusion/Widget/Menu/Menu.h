#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    class FUSIONWIDGETS_API FMenu : public FPopup
    {
        FUSION_WIDGET(FMenu, FPopup)
    protected:

        FMenu();

        void Construct() override;

    public: // - Public API -

        //! @brief Asks every item again if it is checked.
        void RefreshChecks();

    private: // - Internal -

        Ref<FVerticalStack> m_ContentBox;

    public: // - Fusion Properties -

        template<typename TSelf, typename... TArgs> requires std::invocable<FVerticalStack&, const TArgs&...>
        TSelf& operator()(this TSelf& self, const TArgs&... children)
        {
            (*self.m_ContentBox)(children...);
            return self;
        }

    };
    
} // namespace Fusion
