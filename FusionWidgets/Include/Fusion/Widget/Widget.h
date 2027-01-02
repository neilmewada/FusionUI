#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    struct FWidgetBuilder
    {
        FWidgetBuilder() {}
    };

    enum class EWidgetFlags : u32
    {
	    None = 0,
        PaintDirty = FUSION_BIT(0),
        LayoutDirty = FUSION_BIT(1),
        Faulted = FUSION_BIT(2),
        ForcePaintBoundary = FUSION_BIT(3),
        ForceCompositingBoundary = FUSION_BIT(4),
        CachedPaintBoundary = FUSION_BIT(5),
        CachedCompositingBoundary = FUSION_BIT(6),
        Hidden = FUSION_BIT(7),
        Excluded = FUSION_BIT(8),
        Focusable = FUSION_BIT(9),

        // If the widget is still in the Construct() method.
        PendingConstruction = FUSION_BIT(10),

        StyleScopeBoundary = FUSION_BIT(11),

        ForceLayoutBoundary = FUSION_BIT(12),

        TitleBarHint = FUSION_BIT(13),

        SelfHitTestDisabled = FUSION_BIT(14),
    };
    FUSION_ENUM_CLASS_FLAGS(EWidgetFlags);

    //! @brief What has to be redone when a property changes.
    enum class EPropertyDirtyFlags : u8
    {
        None = 0,
        Paint = FUSION_BIT(0),
        Layout = FUSION_BIT(1),
        LayoutAndPaint = Layout | Paint,
    };
    FUSION_ENUM_CLASS_FLAGS(EPropertyDirtyFlags);
    
    class FUSIONWIDGETS_API FWidget : public FObject
    {
        FUSION_WIDGET(FWidget, FObject)
    protected:

        FWidget();

    public:

        ~FWidget();

        // - Flags -

        virtual void MarkPaintDirty();

        virtual void MarkLayoutDirty();

        bool TestWidgetFlags(EWidgetFlags flags) const { return FEnumHasAllFlags(m_WidgetFlags, flags); }

        bool IsHidden()    const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::Hidden); }

        bool IsFaulted()   const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::Faulted); }

        bool IsExcluded()  const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::Excluded); }

        bool IsFocusable() const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::Focusable); }

        bool IsPaintDirty() const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::PaintDirty); }

        bool IsLayoutDirty() const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::LayoutDirty); }

        bool IsSelfHitTestEnabled() const { return !FEnumHasFlag(m_WidgetFlags, EWidgetFlags::SelfHitTestDisabled); }

        bool IsWidgetPendingConstruction() const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::PendingConstruction); }

        bool IsStyleScopeBoundary() const { return FEnumHasFlag(m_WidgetFlags, EWidgetFlags::StyleScopeBoundary); }

        virtual void OnPropertyModified(const FName& propertyName);

    protected:

        void OnAfterConstruct() override final;

        virtual void Construct() {}

        virtual void OnWidgetConstructed() {}

    public:

        // - Getters -

        Ref<FApplicationInstance> GetApplication() const;

        Ref<FWidget> GetParentWidget() const { return m_ParentWidget.Lock(); }

        Ref<FSurface> GetParentSurface() const { return m_ParentSurface.Lock(); }

        //! @brief Returns the cached layer space transform, which can be used to transform local position to Layer space position.
        const FAffineTransform& GetCachedLayerSpaceTransform() const { return m_CachedLayerSpaceTransform; }

        //! @brief Computes and returns the transform that can be used to transform local position to Global (i.e. surface space) position.
        FAffineTransform GetGlobalTransform() const;

        //! @brief Converts a global space (i.e. surface space) position into Widget's local space position.
        FVec2 GlobalToLocalPoint(FVec2 globalPoint) const;

        FAffineTransform GetChildTransform();

        virtual int GetChildCount() { return 0; }

        virtual Ref<FWidget> GetChildAt([[maybe_unused]] u32 index) { return nullptr; }

        int GetIndexOfChild(Ref<FWidget> child);

        EStyleState GetStyleState();

        // - Layout -

        virtual bool IsLayoutBoundary();

        FVec2 GetLayoutPosition() const { return m_LayoutPosition; }

        FVec2 GetLayoutSize() const { return m_LayoutSize; }

        void SetLayoutPosition(FVec2 newPosition);

        FVec2 GetDesiredSize() const { return m_DesiredSize; }

        FVec2 GetMinimumContentSize();

        FVec2 ApplyLayoutConstraints(FVec2 desiredSize);

        virtual FVec2 MeasureContent(FVec2 availableSize);

        virtual void ArrangeContent(FVec2 finalSize);

        void ArrangeContentBase(FVec2 finalSize);

        // - Style -

        //! @brief Clears the cached style, resolves the style again, and then applies it. Use sparingly, and prefer using ApplyStyle() over this.
        void RefreshStyle();

        //! @brief Applied the already cached style if it exists, otherwise it resolves and then applies it.
        void ApplyStyle();

        void RefreshStyleRecursively();

        FName ResolveStyleName();

        Ref<FStyle> ResolveStyle();

        inline bool TestStyleState(EStyleState state) const { return FEnumHasAllFlags(m_StyleState, state); }

        // Hierarchy

        virtual void SetParentSurfaceRecursive(Ref<FSurface> surface);

        void DetachFromParent();

        virtual void DetachChild([[maybe_unused]] Ref<FWidget> child) {}

        virtual void OnAttachedToParent(Ref<FWidget> parent);

        virtual void OnDetachedFromParent(Ref<FWidget> parent);

        Ref<FWidget> FindSubWidgetTypeInHierarchy(FTypeID widgetClassId);

        template<class TWidget>
        Ref<FWidget> FindSubWidgetTypeInHierarchy()
        {
            return FindSubWidgetTypeInHierarchy(TWidget::StaticClassTypeID());
        }

        // - Layer -

        bool IsBoundary() const { return IsCompositingBoundary() || IsPaintBoundary(); }

        bool IsPaintBoundary() const;

        bool IsCompositingBoundary() const;

        void UpdateBoundaryFlags();

        // - Cursor -

        virtual FCursor GetActiveCursorAt([[maybe_unused]] FVec2 localPos) { return FCursor::Inherit(); }

        // - Paint -

        virtual void Paint(FPainter& painter);
        virtual void PaintOverContent(FPainter& painter);

        // - Clip -

        virtual FShape GetClipShape() const { return EShapeType::None; }

        bool IsClipContent() const { return GetClipShape().GetShapeType() != EShapeType::None; }

        // - Event -

        virtual void OnMouseEnter([[maybe_unused]] FMouseEvent& event) {}
        virtual void OnMouseLeave([[maybe_unused]] FMouseEvent& event) {}
        virtual FEventReply OnMouseMove([[maybe_unused]] FMouseEvent& event) { return FEventReply::Unhandled(); }
        virtual FEventReply OnMouseButtonDown([[maybe_unused]] FMouseEvent& event) { return FEventReply::Unhandled(); }
        virtual FEventReply OnMouseButtonUp([[maybe_unused]] FMouseEvent& event) { return FEventReply::Unhandled(); }
        virtual FEventReply OnMouseWheel([[maybe_unused]] FMouseEvent& event) { return FEventReply::Unhandled(); }
        virtual FEventReply OnKeyDown([[maybe_unused]] FKeyEvent& event) { return FEventReply::Unhandled(); }
        virtual FEventReply OnKeyUp([[maybe_unused]] FKeyEvent& event) { return FEventReply::Unhandled(); }
        virtual FEventReply OnTextInput([[maybe_unused]] FTextInputEvent& event) { return FEventReply::Unhandled(); }
        virtual void OnFocusChanged([[maybe_unused]] FFocusEvent& event) {}

        virtual void OnEnabled() {}
        virtual void OnDisabled() {}

        virtual bool ShouldHitTestChildren([[maybe_unused]] FVec2 localMousePos) { return true; }

        bool SelfHitTest(FVec2 localMousePos);

        // - Internal -

        // For internal use only!
        void SetParentWidget(Ref<FWidget> newParentWidget) { m_ParentWidget = newParentWidget; }

        // For internal use only!
        void SetParentSurface(Ref<FSurface> surface) { m_ParentSurface = surface; }

        // For internal use only!
        void SetFaulted();

    protected:

        void LinkChild(Ref<FWidget> child);
        void UnlinkChild(Ref<FWidget> child);

        // For internal use only!
        void SetWidgetFlag(EWidgetFlags flag, bool set);

        void SetStyleStateFlag(EStyleState state, bool set);

        // - Property Setters -
        // Used by the FUSION_PROPERTY macros.

        //! @brief  INTERNAL USE ONLY. Does nothing if the value is already the same.
        template<typename T>
        void SetPropertyValue(T& storage, const T& value, const FName& name, EPropertyDirtyFlags dirtyFlags)
        {
            if constexpr (TFEquitable<T>::Value)
            {
                if (TFEquitable<T>::AreEqual(storage, value))
                    return;
            }

            storage = value;
            NotifyPropertyModified(name, dirtyFlags);
        }

        //! @brief INTERNAL USE ONLY. Notifies only if the value that shows has changed.
        template<typename T, typename TCallback>
        void ChangeStyleProperty(TStyleProperty<T>& property, const FName& name, EPropertyDirtyFlags dirtyFlags, TCallback&& change)
        {
            const T before = property.Get(); // A copy, because the change can free the inline value.
            change();

            if constexpr (TFEquitable<T>::Value)
            {
                if (TFEquitable<T>::AreEqual(before, property.Get()))
                    return;
            }

            NotifyPropertyModified(name, dirtyFlags);
        }

        //! @brief INTERNAL USE ONLY. Moves a style property to the value that the style has for the current state.
        template<typename TSelf, typename T, typename TGetter, typename TSetter>
        void ApplyStyleProperty(this TSelf& self, FStyle& style, const FName& name, const TStyleProperty<T>& property, TGetter getter, TSetter setStyled)
        {
            T target;
            if (!style.TryGet(name, target, self.GetStyleState()))
                target = property.GetDefault();

            // Code has set the property, so the style's value is stored underneath, where nobody can see it.
            // It needs no transition, and a running animation belongs to the code.
            if (property.HasInline())
            {
                setStyled(self, target);
                return;
            }

            const T* transitionTarget = nullptr;
            if constexpr (FAnimatable<T>::Supported)
                transitionTarget = FAnimate::FindTarget<T>(&self, name);

            // Comparing with where the property is now, instead of where it is heading, would leave the old transition
            // running when a state flips back before the value has moved.
            if constexpr (TFEquitable<T>::Value)
            {
                if (TFEquitable<T>::AreEqual(transitionTarget ? *transitionTarget : property.GetStyled(), target))
                    return;
            }

            if constexpr (FAnimatable<T>::Supported)
            {
                FTransition transition;
                if (!style.TryGetTransition(name, transition))
                    transition.Type = ETransitionType::None;

                if (transition.Type == ETransitionType::Tween)
                {
                    FAnimate::Tween(name, &self, getter, setStyled)
                        .To(target)
                        .Duration(transition.Tween.Duration)
                        .Easing(transition.Tween.Easing)
                        .Delay(transition.Tween.Delay)
                        .Play();
                    return;
                }

                if (transition.Type == ETransitionType::Spring)
                {
                    FAnimate::Spring(name, &self, getter, setStyled)
                        .Target(target)
                        .Damping(transition.Spring.Damping)
                        .Stiffness(transition.Spring.Stiffness)
                        .Delay(transition.Spring.Delay)
                        .Play();
                    return;
                }
            }

            // Otherwise the old transition would overwrite the target.
            if (transitionTarget)
                self.GetApplication()->TerminateAnimation(&self, name);

            setStyled(self, target);
        }

    private:

        //! INTERNAL USE ONLY.
        void NotifyPropertyModified(const FName& name, EPropertyDirtyFlags dirtyFlags)
        {
            // Virtual calls don't reach the derived class from a constructor.
            if (FEnumHasFlag(GetFlags(), EObjectFlags::PendingConstruction))
                return;

            OnPropertyModified(name);

            if (FEnumHasFlag(dirtyFlags, EPropertyDirtyFlags::Layout))
                MarkLayoutDirty();
            if (FEnumHasFlag(dirtyFlags, EPropertyDirtyFlags::Paint))
                MarkPaintDirty();
        }

    public: 
    	
    	// - Fusion Properties -

        FUSION_LAYOUT_PROPERTY(FMargin, Margin);

        __FUSION_STYLE_PROPERTIES_FWIDGET(
            (FMargin,          Padding,    Layout),
            (FAffineTransform, Transform,  Paint)
        );

        FUSION_LAYOUT_PROPERTY(FVec2, Pivot);

        FUSION_LAYOUT_PROPERTY(f32, MinWidth);
        FUSION_LAYOUT_PROPERTY(f32, MinHeight);

        FUSION_LAYOUT_PROPERTY(f32, MaxWidth);
        FUSION_LAYOUT_PROPERTY(f32, MaxHeight);

        FUSION_LAYOUT_PROPERTY(f32, FillRatio);

        //! @brief Fades this widget and everything in it, from 0 to 1. Each piece fades on its own, so overlapping pieces show through each other.
        FUSION_STATE_PROPERTY(f32, Opacity); // Only needs a new frame, not a repaint.

        FUSION_PROPERTY(FName, Style);
        FUSION_PROPERTY(FName, SubStyle);
        FUSION_PROPERTY(EStyleState, PropagatedStyleStates);

        FUSION_LAYOUT_PROPERTY(EHAlign, HAlign);
        FUSION_LAYOUT_PROPERTY(EVAlign, VAlign);

        FUSION_PROPERTY_SET(f32, Width)
        {
            return self
                .MinWidth(value)
                .MaxWidth(value);
        }

        FUSION_PROPERTY_SET(f32, Height)
        {
            return self
                .MinHeight(value)
                .MaxHeight(value);
        }

        //! @brief Gives this widget its own layer, so that it and the widgets around it repaint separately.
        //! Use it on widgets that repaint often, or on large groups that rarely do. Each layer has a small cost.
        FUSION_PROPERTY_SET(bool, ForcePaintBoundary)
        {
            if (self.TestWidgetFlags(EWidgetFlags::ForcePaintBoundary) == value)
                return self;

            static_cast<FWidget&>(self).SetWidgetFlag(EWidgetFlags::ForcePaintBoundary, value);
            self.UpdateBoundaryFlags();
            return self;
        }

        FUSION_PROPERTY_GET(bool, Excluded)
        {
            return IsExcluded();
        }

        FUSION_PROPERTY_SET(bool, Excluded)
        {
            if (self.Excluded() == value)
                return self;
            static_cast<FWidget&>(self).SetWidgetFlag(EWidgetFlags::Excluded, value);

            // Mark the parent, as an excluded widget isn't arranged and so never clears its own dirty flag.
            if (Ref<FWidget> parent = self.GetParentWidget())
                parent->MarkLayoutDirty();
            else
                self.MarkLayoutDirty();
            return self;
        }

        FUSION_PROPERTY_GET(bool, SelfHitTestEnabled)
        {
            return IsSelfHitTestEnabled();
        }

        FUSION_PROPERTY_SET(bool, SelfHitTestEnabled)
        {
            if (self.IsSelfHitTestEnabled() == value)
                return self;
            static_cast<FWidget&>(self).SetWidgetFlag(EWidgetFlags::SelfHitTestDisabled, !value);
            self.MarkLayoutDirty();
            return self;
        }

        FUSION_PROPERTY_GET(bool, Focusable)
        {
            return IsFocusable();
        }

        FUSION_PROPERTY_SET(bool, Focusable)
        {
            static_cast<FWidget&>(self).SetWidgetFlag(EWidgetFlags::Focusable, value);
            return self;
        }

        FUSION_PROPERTY_GET(bool, Visible)
        {
            return !IsHidden();
        }

        FUSION_PROPERTY_SET(bool, Visible)
        {
            if (self.IsHidden() == !value)
                return self;
            static_cast<FWidget&>(self).SetWidgetFlag(EWidgetFlags::Hidden, !value);
            self.MarkPaintDirty();
            return self;
        }

        FUSION_PROPERTY_GET(bool, Enabled)
        {
            return !TestStyleState(EStyleState::Disabled);
        }

        FUSION_PROPERTY_SET(bool, Enabled)
        {
            static_cast<FWidget&>(self).SetEnabledRecursive(value, self.GetParentWidget());
            return self;
        }

        FUSION_PROPERTY_SET(bool, StyleScopeBoundary)
        {
            static_cast<FWidget&>(self).SetWidgetFlag(EWidgetFlags::StyleScopeBoundary, value);
            return self;
        }

        void SetEnabledRecursive(bool enabled, Ref<FWidget> parent = nullptr);

        bool IsAncestorDisabled();
        bool IsAncestorExcluded();
        bool IsAncestorHidden();

        template<typename TWidget> requires TFIsDerivedClass<FWidget, TWidget>::Value
        TWidget& Assign(TWidget*& out)
        {
            out = (TWidget*)this;
            return *out;
        }

        template<typename TWidget> requires TFIsDerivedClass<FWidget, TWidget>::Value
        TWidget& Assign(Ref<TWidget>& out)
        {
            out = (TWidget*)this;
            return *out;
        }

        FUSION_PROPERTY_SET(FString, Name)
        {
            self.SetName(value);
            return self;
        }

    protected:

        // - Layout - 

        FVec2 m_LayoutPosition;

        FVec2 m_LayoutSize;

        FVec2 m_DesiredSize;

    private:

        // - Internal - 

        WeakRef<FWidget> m_ParentWidget;

        WeakRef<FSurface> m_ParentSurface;

        // - Cache -

        FAffineTransform m_CachedLayerSpaceTransform;
        FRect m_CachedLayerSpaceAABB;
        Ref<FStyle> m_CachedStyle;
        bool m_StyleCached = false;

        EWidgetFlags m_WidgetFlags = EWidgetFlags::None;
        EStyleState m_StyleState = EStyleState::Default;

        friend class FLayer;
        friend class FSurface;
    };

} // namespace Fusion
