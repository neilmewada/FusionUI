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

        if (options.Size.x <= 0 || options.Size.y <= 0)
        {
            FUSION_LOG_ERROR("Popup", "OpenPopup() needs a size, because surfaces cannot fit their content yet.");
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

        Ref<FSurface> popupSurface = nullptr;

        if (ShouldOpenNative(parentNativeSurface, isNested, options.Policy))
        {
            const f32 scale = parentNativeSurface->GetWindowUnitScale();

            // The OS counts from the parent window, so add the offsets of any overlays in between.
            const FVec2 position = (options.Position - parent->WindowToSurfacePoint(FVec2())) * scale;
            const FVec2 size = options.Size * scale;

            FPlatformWindowInfo info;
            info.Resizable = false;
            info.OpenPos = FVec2i(FMath::RoundToInt(position.x), FMath::RoundToInt(position.y));
            info.WindowFlags = EPlatformWindowFlags::PopupMenu | EPlatformWindowFlags::NotFocusable;

            popupSurface = NewObject<FNativeSurface>(parent.Get(), "Popup", FVec2i(FMath::RoundToInt(size.x), FMath::RoundToInt(size.y)), info);

            if (!parent->AddChildSurface(popupSurface))
                return nullptr;
        }
        else
        {
            Ref<FOverlaySurface> overlay = NewObject<FOverlaySurface>(parent.Get(), "Popup");

            if (!parent->AddChildSurface(overlay))
                return nullptr;

            overlay->SetPositionInParent(options.Position);
            overlay->SetSize(options.Size);

            popupSurface = overlay;
        }

        // A click in the popup must not take the focus from the widget that opened it.
        popupSurface->SetAcceptsKeyboard(false);

        popupSurface->SetOwningWidget(content);

        if (options.BlocksBackground && !isNested)
        {
            if (activePopup)
                activePopup->Close();

            m_BlockingPopup = popupSurface;
        }

        return popupSurface;
    }

    bool FPopupManager::IsBlocked(Ref<FSurface> surface) const
    {
        Ref<FSurface> activePopup = m_BlockingPopup.Lock();
        if (!activePopup || activePopup->IsClosing())
            return false;

        return !FSurface::IsSameOrInside(surface, activePopup);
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
