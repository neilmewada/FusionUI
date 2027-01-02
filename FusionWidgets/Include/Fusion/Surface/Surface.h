#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FWidget;
    class FSurfaceRoot;
    
    class FUSIONWIDGETS_API FSurface : public FObject
    {
        FUSION_CLASS(FSurface, FObject)
    protected:

        FSurface(FName name = "Surface");

    public:

        ~FSurface() override;

        static bool IsSameOrInside(Ref<FSurface> surface, Ref<FSurface> ancestor);

        // - Getters -

        FVec2 GetAvailableSize() const { return m_AvailableSize; }

        FVec2 GetPixelSize() const { return m_PixelSize; }

        f32 GetDpiScale() const { return m_DpiScale; }

        Ref<FSurfaceRoot> GetRootWidget() const { return m_RootWidget; }

        Ref<FSurface> GetParentSurface() const { return m_ParentSurface.Lock(); }

        u32 GetChildSurfaceCount() const { return (u32)m_ChildSurfaces.Size(); }

        Ref<FSurface> GetChildSurface(u32 index) const { return m_ChildSurfaces[index]; }

        Ref<FLayerTree> GetLayerTree() const { return m_LayerTree; }

        Ref<FWidget> GetFocusedWidget() const { return m_CurFocusedWidget.Lock(); }

        Ref<FApplicationInstance> GetApplication() const { return m_Application.Lock(); }

        bool HasRenderTarget() const { return m_RenderTarget.IsValid(); }

        virtual bool IsNativeSurface() const { return false; }

        Ref<FNativeSurface> GetNativeSurface();

        //! @brief Window this surface belongs to, if any.
        virtual FWindowHandle GetWindowHandle() const { return FWindowHandle::NullValue; }

        virtual ETitleBarStyle GetNativeTitleBarStyle() const { return ETitleBarStyle::NoTitleBar; }

        Ref<FTheme> GetTheme() const;

        FWidget* HitTestWidget(FVec2 pos, FWidget* widget = nullptr);

        Ref<FSurface> HitTestSurface(FVec2 mousePositionInWindow);

        virtual bool SelfHitTest(FVec2 mousePositionInWindow);

        virtual void SetPositionInParent([[maybe_unused]] FVec2 position) {}
        virtual void SetSize([[maybe_unused]] FVec2 size) {}

        virtual void Show() {}

        // - Input Settings -

        //! @brief If false, the mouse goes to whatever is behind this surface. Child surfaces are not affected.
        bool AcceptsMouse() const { return m_AcceptsMouse; }
        void SetAcceptsMouse(bool value) { m_AcceptsMouse = value; }

        //! @brief If false, pressing this surface leaves the keyboard where it is, and its widgets cannot gain focus.
        bool AcceptsKeyboard() const { return m_AcceptsKeyboard; }
        void SetAcceptsKeyboard(bool value) { m_AcceptsKeyboard = value; }

        // - Hierarchy -

        //! @brief Returns false if the surface could not be initialized. It is not added then.
        bool AddChildSurface(Ref<FSurface> surface);
        void RemoveChildSurface(Ref<FSurface> surface);

        // - Coordinate Transforms -

        //! @brief Converts a window-relative point in logical window units to
        //! surface space. Native surfaces cover their whole window, so they return
        //! it unchanged; nested surfaces offset by their own origin.
        virtual FVec2 WindowToSurfacePoint(FVec2 position) = 0;

        virtual FVec2 GetPositionInParent() { return {}; }

        // - Events -

        virtual void RequestTextInput() {}
        virtual void ReleaseTextInput() {}

        virtual void DispatchMouseEvents();
        virtual void DispatchKeyEvents();

        virtual void OnMouseLeftSurface();

        // Called when this surface starts or stops receiving key events. The focused widget
        // is notified but remembered, so it regains focus along with the surface.
        virtual void OnKeyboardGained();
        virtual void OnKeyboardLost();

        void ProcessReply(Ref<FWidget> sender, const FEventReply& reply);

        // Returns the next/prev focusable widget in depth-first order, wrapping around.
        // Pass reverse=true for Shift+Tab (backwards). Returns nullptr if none found.
        Ref<FWidget> FindNextFocusable(Ref<FWidget> current, bool reverse);

        // - Lifecycle -

        virtual void TickSurface();

        virtual void OnSurfaceResize();

        //! @brief Closes this surface and its child surfaces for good. It cannot be reopened.
        //! Safe to call from its own widgets: the cleanup runs later in the same tick or the next one.
        void Close();

        //! @brief Whether this surface or one of its ancestors is about to be closed. It gets no new input.
        bool IsClosing() const;

    protected:

        // Does the actual closing. Only the application calls this, outside of event dispatch.
        void FinishClose();

        // Returning false must leave nothing to clean up, because Shutdown() is not called then.
        virtual bool Initialize();

        virtual void Shutdown();

        //! @brief Also updates the overlays inside. Child windows have their own scale.
        virtual void SetDpiScale(f32 scale);

    public:

        // - Widget -

        void SetOwningWidget(Ref<FWidget> widget);

        void SetOwningWidget(FWidget& widget);

        // - Layout -

        void AddPendingLayoutRoot(Ref<FWidget> layoutRoot);

        void MarkRootLayoutDirty();

        // - Compositing -

        void MarkLayerTreeSyncNeeded();

        //! @brief Draws the window again in the next tick. Repainting already does this; only call it when
        //! something else changes how the window looks, such as moving an overlay.
        void MarkCompositeNeeded();

        //! @param inheritedClips Clips around this layer in its parents, innermost first and in this layer's space.
        static void CompositeLayer(IPtr<FRenderSnapshot> snapshot, Ref<FLayer> layer, int layerIndex, FMat4 surfaceTransform,
            const TArray<FUIClipRect>& inheritedClips = {}, f32 inheritedOpacity = 1.0f);

        void CompositeSurface(IPtr<FRenderSnapshot> snapshot, FMat4 surfaceTransform = FMat4::Identity());

        // - Style -

        void RefreshStyleRecursively(Ref<FWidget> widget = nullptr);

    protected:

        void UpdateCursor(Ref<FWidget> hoveredWidget, FVec2 surfaceMousePos);

        // Sends OnFocusChanged to `widget`, if any. `focusedWidget` is the one that has focus afterwards.
        void NotifyFocusChanged(Ref<FWidget> widget, bool gotFocus, Ref<FWidget> focusedWidget);

        // Applies m_NextFocusWidget: fires FocusChanged events and updates m_CurFocusedWidget.
        void ApplyPendingFocus();

        // Drops hover, press, capture and focus, and notifies the affected widgets.
        void ResetInputState();

        FRenderTargetHandle m_RenderTarget;

        FVec2 m_AvailableSize;

        FVec2 m_PixelSize;

        f32 m_DpiScale = 1.0f;

    private:

        Ref<FLayerTree> m_LayerTree;

        THashSet<FUuid> m_PendingLayoutRootIds;
        TArray<Ref<FWidget>> m_PendingLayoutRoots;

        TArray<Ref<FSurface>> m_ChildSurfaces;

        WeakRef<FSurface> m_ParentSurface;

        WeakRef<FApplicationInstance> m_Application;

        Ref<FSurfaceRoot> m_RootWidget;

        FRenderBackendCapabilities m_RenderCapabilities{};

        // - Style -

        Ref<FTheme> m_Theme;

        // - Event -

        bool m_AcceptsMouse    = true;
        bool m_AcceptsKeyboard = true;

        TArray<WeakRef<FWidget>> m_HoveredWidgetStack;
        std::array<WeakRef<FWidget>, 5> m_PressedWidgetPerButton;
        WeakRef<FWidget> m_CurFocusedWidget, m_NextFocusWidget;
        bool             m_bNextFocusFromKeyboard = false;
        WeakRef<FWidget> m_CapturedWidget;
        bool             m_CapturedWidgetCursorOverride = false;
        bool             m_bIsClosing = false;
        bool             m_NeedsComposite = true;

        friend class FApplicationInstance;
    };

} // namespace Fusion
