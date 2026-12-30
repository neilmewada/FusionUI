#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    class FUSIONWIDGETS_API FPopup : public FDecoratedBox
    {
        FUSION_WIDGET(FPopup, FDecoratedBox)
    protected:

        FPopup();

    public: // - Public API -

        //! @brief Opens next to a widget, such as a combo box or a menu item.
        bool Open(Ref<FWidget> anchor);

        //! @brief Opens at a point in the parent surface's space, such as FMouseEvent::MousePosition.
        bool OpenAt(Ref<FSurface> parent, FVec2 surfacePosition);

        void Close();

    private: // - Internal -

        bool OpenInternal(Ref<FSurface> parent, FRect surfaceAnchor);

    public: // - Fusion Properties -

        FUSION_STATE_PROPERTY(bool, BlocksBackground);   // default true
        FUSION_STATE_PROPERTY(bool, AcceptsKeyboard);    // default false
        FUSION_STATE_PROPERTY(EPopupPolicy, Policy);     // default Auto
    };
    
} // namespace Fusion
