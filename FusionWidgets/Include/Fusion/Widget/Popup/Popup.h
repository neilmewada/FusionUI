#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FPopup;

    FUSION_SIGNAL_TYPE(FPopupSignal, FPopup* popup);

    class FUSIONWIDGETS_API FPopup : public FDecoratedBox
    {
        FUSION_WIDGET(FPopup, FDecoratedBox)
    protected:

        FPopup();

        void SetParentSurfaceRecursive(Ref<FSurface> surface) override;

    public: // - Public API -

        //! @brief Opens next to a widget, such as a combo box or a menu item.
        bool Open(Ref<FWidget> anchor);

        //! @brief Opens at a point in the parent surface's space, such as FMouseEvent::MousePosition.
        bool OpenAt(Ref<FSurface> parent, FVec2 surfacePosition);

        //! @brief Does nothing if this isn't open as a popup, for example when placed directly in a window.
        void Close();

        bool IsOpen() const;

        //! @brief The widget it was opened next to. Null after OpenAt().
        Ref<FWidget> GetAnchor() const { return m_Anchor.Lock(); }

    private: // - Internal -

        bool OpenInternal(Ref<FSurface> parent, FRect surfaceAnchor);

        WeakRef<FWidget> m_Anchor;

        // Stays false if it is only placed in a window, like any other widget.
        bool m_IsOpened = false;

    public: // - Fusion Properties -

        FUSION_STATE_PROPERTY(bool, BlocksBackground);   // default true
        FUSION_STATE_PROPERTY(bool, AcceptsKeyboard);    // default false
        FUSION_STATE_PROPERTY(EPopupPolicy, Policy);     // default Auto
        FUSION_STATE_PROPERTY(EPopupPlacement, Placement); // default Below

        //! @brief However it closes: Close(), Escape, a click outside, or together with its parent.
        FUSION_SIGNAL(FPopupSignal, OnClosed);
    };
    
} // namespace Fusion
