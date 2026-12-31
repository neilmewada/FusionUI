#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FMenuItem;

    class FUSIONWIDGETS_API FMenu : public FPopup
    {
        FUSION_WIDGET(FMenu, FPopup)
    protected:

        FMenu();

        void Construct() override;

        void SetParentSurfaceRecursive(Ref<FSurface> surface) override;

    public: // - Public API -

        //! @brief Asks every item again if it is checked.
        void RefreshChecks();

        //! @brief Lines up the items' texts: if one item has a check or an icon, every item gets the space for it.
        //! Runs when the menu opens. Call it after changing the checks or icons of an open menu.
        void AlignItems();

        //! @brief Called by the items. After a short delay, opens the item's submenu and closes any other. Null if the mouse left the item.
        void SetHoveredItem(Ref<FMenuItem> item);

    private: // - Internal -

        void OnHoverDelayEnded();

        Ref<FVerticalStack> m_ContentBox;

        Ref<FTimer> m_HoverTimer;
        WeakRef<FMenuItem> m_HoveredItem;

    public: // - Fusion Properties -

        template<typename TSelf, typename... TArgs> requires std::invocable<FVerticalStack&, const TArgs&...>
        TSelf& operator()(this TSelf& self, const TArgs&... children)
        {
            (*self.m_ContentBox)(children...);
            return self;
        }

    };
    
} // namespace Fusion
