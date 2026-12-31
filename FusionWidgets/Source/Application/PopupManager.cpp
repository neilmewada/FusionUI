#include "Fusion/Widgets.h"

namespace Fusion
{

    FPopupManager::FPopupManager() : Super("PopupManager")
    {
	    
    }

    Ref<FSurface> FPopupManager::OpenPopup(Ref<FSurface> parent, Ref<FPopup> popup, const FRect& surfaceAnchor)
    {
        if (!parent || !popup || parent->IsClosing())
        {
            FUSION_LOG_ERROR("Popup", "OpenPopup() needs a popup and an open parent surface.");
            return nullptr;
        }

        Ref<FNativeSurface> parentNativeSurface = parent->GetNativeSurface();
        if (!parentNativeSurface)
        {
            FUSION_LOG_ERROR("Popup", "OpenPopup() needs a parent surface that is inside a window.");
            return nullptr;
        }

        Ref<FSurface> activePopup = m_BlockingPopup.Lock();
        const bool isNested = FSurface::IsSameOrInside(parent, activePopup);

        const bool isNative = ShouldOpenNative(parentNativeSurface, isNested, popup->Policy());

        // Placement works in UI units, relative to the parent's window.
        const FVec2 parentOrigin = -parent->WindowToSurfacePoint(FVec2());
        const FRect windowAnchor = surfaceAnchor.Translate(parentOrigin);
        const FRect bounds = GetPopupBounds(parentNativeSurface, windowAnchor, isNative);

        Ref<FSurface> popupSurface = nullptr;

        if (isNative)
        {
            FPlatformWindowInfo info;
            info.Resizable = false;
            // Without Transparent, the area outside rounded corners is black.
            info.WindowFlags = EPlatformWindowFlags::PopupMenu | EPlatformWindowFlags::Transparent;
            if (!popup->AcceptsKeyboard())
                info.WindowFlags |= EPlatformWindowFlags::NotFocusable;

            // Measuring needs a window, so it stays hidden until it has its real size and position.
            info.Hidden = true;
            popupSurface = NewObject<FNativeSurface>(parent.Get(), "Popup", FVec2i(32, 32), info);
        }
        else
        {
            popupSurface = NewObject<FOverlaySurface>(parent.Get(), "Popup");
        }

        if (!parent->AddChildSurface(popupSurface))
            return nullptr;

        // Before measuring, because widgets get their font and style through the surface.
        popupSurface->SetOwningWidget(popup);

        const FVec2 size = MeasurePopup(popupSurface, FVec2(), bounds.GetSize());
        if (size.x <= 0 || size.y <= 0)
        {
            FUSION_LOG_ERROR("Popup", "The popup was not opened, because it measured as empty. Give it content or a size.");
            popupSurface->Close();
            return nullptr;
        }

        popupSurface->SetSize(size);
        popupSurface->SetPositionInParent(PlacePopup(windowAnchor, size, bounds, popup->Placement()) - parentOrigin);

        // A click in the popup must not take the focus from the widget that opened it.
        popupSurface->SetAcceptsKeyboard(popup->AcceptsKeyboard());

        if (popup->BlocksBackground() && !isNested)
        {
            if (activePopup)
                activePopup->Close();

            m_BlockingPopup = popupSurface;
        }

        popupSurface->Show();

        return popupSurface;
    }

    bool FPopupManager::HasBlockingPopup() const
    {
        Ref<FSurface> activePopup = m_BlockingPopup.Lock();
        return activePopup && !activePopup->IsClosing();
    }

    bool FPopupManager::IsBlocked(Ref<FSurface> surface) const
    {
        return HasBlockingPopup() && !FSurface::IsSameOrInside(surface, m_BlockingPopup.Lock());
    }

    void FPopupManager::ClosePopup()
    {
        Ref<FSurface> popup = m_BlockingPopup.Lock();
        if (!popup)
            return;

        popup->Close();
        m_BlockingPopup = nullptr;
    }

    void FPopupManager::CloseLastPopup()
    {
        Ref<FSurface> popup = m_BlockingPopup.Lock();
        if (!popup)
            return;

        while (popup->GetChildSurfaceCount() > 0)
            popup = popup->GetChildSurface(popup->GetChildSurfaceCount() - 1);

        popup->Close();
    }

    static bool IsAnchorPressed(Ref<FSurface> popupSurface, FVec2 pressedAt)
    {
        Ref<FWidget> content = popupSurface->GetRootWidget()->Child();
        Ref<FPopup> popup = content ? content->Cast<FPopup>() : nullptr;
        Ref<FWidget> anchor = popup ? popup->GetAnchor() : nullptr;

        return anchor && anchor->SelfHitTest(anchor->GlobalToLocalPoint(pressedAt));
    }

    void FPopupManager::CloseChildPopups(Ref<FSurface> surface, std::optional<FVec2> pressedAt)
    {
        if (!HasBlockingPopup() || !FSurface::IsSameOrInside(surface, m_BlockingPopup.Lock()))
            return;

        for (u32 i = 0; i < surface->GetChildSurfaceCount(); i++)
        {
            Ref<FSurface> child = surface->GetChildSurface(i);

            if (!pressedAt || !IsAnchorPressed(child, *pressedAt))
                child->Close();
        }
    }

    bool FPopupManager::ShouldOpenNative(Ref<FSurface> parentWindow, bool isNested, EPopupPolicy policy) const
    {
        // Same type as the popup it opens from: an overlay would be cut off at the edge of a native popup's window.
        if (isNested)
            return FSurface::IsSameOrInside(parentWindow, m_BlockingPopup.Lock());

        Ref<FApplicationInstance> application = parentWindow->GetApplication();
        if (!application || !application->GetPlatformCapabilities().SupportsMultipleNativeSurface)
            return false;

        if (policy == EPopupPolicy::Auto)
            policy = m_DefaultPolicy;

        return policy != EPopupPolicy::PreferOverlay;
    }

    FRect FPopupManager::GetPopupBounds(Ref<FNativeSurface> parentWindow, const FRect& anchor, bool isNative)
    {
        const FRect windowArea = FRect::FromSize(FVec2(), parentWindow->GetAvailableSize());
        if (!isNative)
            return windowArea;

        IFPlatformBackend* platform = parentWindow->GetApplication()->GetPlatformBackend();
        const f32 scale = parentWindow->GetWindowUnitScale();
        const FVec2 windowPosition = platform->GetWindowPosition(parentWindow->GetWindowHandle()).ToVec2();

        // The anchor picks the monitor, because the window may be spread across two.
        const FVec2 desktopPosition = windowPosition + anchor.GetTopLeft() * scale;
        const FRect workArea = platform->GetMonitorWorkArea(FVec2i(FMath::RoundToInt(desktopPosition.x), FMath::RoundToInt(desktopPosition.y)));

        // Some platforms cannot tell, for example Wayland.
        if (workArea.IsEmpty())
            return windowArea;

        return FRect((workArea.GetTopLeft() - windowPosition) / scale, (workArea.GetBottomRight() - windowPosition) / scale);
    }

    FVec2 FPopupManager::MeasurePopup(Ref<FSurface> popup, FVec2 requestedSize, FVec2 maxSize)
    {
        const bool fitWidth = requestedSize.x <= 0;
        const bool fitHeight = requestedSize.y <= 0;

        if (!fitWidth && !fitHeight)
            return requestedSize;

        const FVec2 availableSize(fitWidth ? maxSize.x : requestedSize.x, fitHeight ? maxSize.y : requestedSize.y);

        // The root and not the content, so that the content's margin is included.
        const FVec2 measuredSize = popup->GetRootWidget()->MeasureContent(availableSize);

        return FVec2(
            fitWidth ? FMath::Min(measuredSize.x, maxSize.x) : requestedSize.x,
            fitHeight ? FMath::Min(measuredSize.y, maxSize.y) : requestedSize.y
        );
    }

    FVec2 FPopupManager::PlacePopup(const FRect& anchor, FVec2 popupSize, const FRect& bounds, EPopupPlacement placement)
    {
        FVec2 position;

        switch (placement)
        {
        case EPopupPlacement::Below:
        {
            const f32 roomBelow = bounds.bottom - anchor.bottom;
            const f32 roomAbove = anchor.top - bounds.top;

            position = FVec2(anchor.left, anchor.bottom);

            if (popupSize.y > roomBelow && roomAbove > roomBelow)
                position.y = anchor.top - popupSize.y;
            break;
        }
        case EPopupPlacement::Right:
        {
            const f32 roomRight = bounds.right - anchor.right;
            const f32 roomLeft = anchor.left - bounds.left;

            position = FVec2(anchor.right, anchor.top);

            if (popupSize.x > roomRight && roomLeft > roomRight)
                position.x = anchor.left - popupSize.x;
            break;
        }
        }

        // Max is last, so a popup larger than the bounds keeps its top-left corner visible.
        position.x = FMath::Max(FMath::Min(position.x, bounds.right - popupSize.x), bounds.left);
        position.y = FMath::Max(FMath::Min(position.y, bounds.bottom - popupSize.y), bounds.top);

        return position;
    }

} // namespace Fusion
