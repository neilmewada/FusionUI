#include "Fusion/Widgets.h"

namespace Fusion
{

    FPopupManager::FPopupManager() : Super("PopupManager")
    {
	    
    }

    Ref<FSurface> FPopupManager::OpenPopup(Ref<FSurface> parent, Ref<FWidget> content, const FPopupOptions& options)
    {
        if (!parent || !content || parent->IsClosing())
        {
            FUSION_LOG_ERROR("Popup", "OpenPopup() needs content and an open parent surface.");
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

        const bool isNative = ShouldOpenNative(parentNativeSurface, isNested, options.Policy);

        // TODO: Measure native popups too, once the platform backend can resize and show a window.
        if (isNative && (options.Size.x <= 0 || options.Size.y <= 0))
        {
            FUSION_LOG_ERROR("Popup", "OpenPopup() needs a size for native popups, because they cannot fit their content yet.");
            return nullptr;
        }

        // Placement works in UI units, relative to the parent's window.
        const FVec2 parentOrigin = -parent->WindowToSurfacePoint(FVec2());
        const FRect anchor = options.Anchor.Translate(parentOrigin);
        const FRect bounds = GetPopupBounds(parentNativeSurface, anchor, isNative);

        Ref<FSurface> popupSurface = nullptr;

        if (isNative)
        {
            const f32 scale = parentNativeSurface->GetWindowUnitScale();
            const bool autoSize = options.Size.x <= 0 || options.Size.y <= 0;

            /*FPlatformWindowInfo info;
            info.Resizable = false;
            info.WindowFlags = EPlatformWindowFlags::PopupMenu;
            info.Hidden = autoSize;

            if (!autoSize)
            {
                const FVec2 osPosition = PlacePopup(anchor, options.Size, bounds) * scale;
	            info.OpenPos = FVec2i(FMath::RoundToInt(osPosition.x), FMath::RoundToInt(osPosition.y));
            }*/

            const FVec2 osPosition = PlacePopup(anchor, options.Size, bounds) * scale;
            const FVec2 osSize = options.Size * scale;

            FPlatformWindowInfo info;
            info.Resizable = false;
            info.OpenPos = FVec2i(FMath::RoundToInt(osPosition.x), FMath::RoundToInt(osPosition.y));
            info.WindowFlags = EPlatformWindowFlags::PopupMenu;
            //info.Hidden = autoSize;
            if (!options.AcceptsKeyboard)
                info.WindowFlags |= EPlatformWindowFlags::NotFocusable;

            popupSurface = NewObject<FNativeSurface>(parent.Get(), "Popup", FVec2i(FMath::RoundToInt(osSize.x), FMath::RoundToInt(osSize.y)), info);

            if (!parent->AddChildSurface(popupSurface))
                return nullptr;

            popupSurface->SetOwningWidget(content);
        }
        else
        {
            Ref<FOverlaySurface> overlay = NewObject<FOverlaySurface>(parent.Get(), "Popup");

            if (!parent->AddChildSurface(overlay))
                return nullptr;

            // Before measuring, because widgets get their font and style through the surface.
            overlay->SetOwningWidget(content);

            const FVec2 size = MeasurePopup(overlay, options.Size, bounds.GetSize());
            if (size.x <= 0 || size.y <= 0)
            {
                FUSION_LOG_ERROR("Popup", "OpenPopup() needs a size, because the content measured as empty.");
                overlay->Close();
                return nullptr;
            }

            overlay->SetPositionInParent(PlacePopup(anchor, size, bounds) - parentOrigin);
            overlay->SetSize(size);

            popupSurface = overlay;
        }

        // A click in the popup must not take the focus from the widget that opened it.
        popupSurface->SetAcceptsKeyboard(options.AcceptsKeyboard);

        if (options.BlocksBackground && !isNested)
        {
            if (activePopup)
                activePopup->Close();

            m_BlockingPopup = popupSurface;
        }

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

    FVec2 FPopupManager::PlacePopup(const FRect& anchor, FVec2 popupSize, const FRect& bounds)
    {
        const f32 roomBelow = bounds.bottom - anchor.bottom;
        const f32 roomAbove = anchor.top - bounds.top;

        FVec2 position = FVec2(anchor.left, anchor.bottom);

        if (popupSize.y > roomBelow && roomAbove > roomBelow)
            position.y = anchor.top - popupSize.y;

        // Max is last, so a popup larger than the bounds keeps its top-left corner visible.
        position.x = FMath::Max(FMath::Min(position.x, bounds.right - popupSize.x), bounds.left);
        position.y = FMath::Max(FMath::Min(position.y, bounds.bottom - popupSize.y), bounds.top);

        return position;
    }

} // namespace Fusion
