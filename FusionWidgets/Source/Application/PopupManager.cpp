#include "Fusion/Widgets.h"

namespace Fusion
{

    FPopupManager::FPopupManager() : Super("PopupManager")
    {
	    
    }

    static bool IsSameOrInside(Ref<FSurface> surface, Ref<FSurface> ancestor)
    {
        if (!ancestor)
            return false;

        for (; surface; surface = surface->GetParentSurface())
        {
            if (surface == ancestor)
                return true;
        }

        return false;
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

        Ref<FSurface> activePopup = m_ActivePopup.Lock();
        const bool isNested = IsSameOrInside(parent, activePopup);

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

        if (!isNested)
        {
            if (activePopup)
                activePopup->Close();

            m_ActivePopup = popupSurface;
        }

        return popupSurface;
    }

    bool FPopupManager::ShouldOpenNative(Ref<FSurface> parentWindow, bool isNested, EPopupPolicy policy) const
    {
        // Same type as the popup it opens from: an overlay would be cut off at the edge of a native popup's window.
        if (isNested)
            return IsSameOrInside(parentWindow, m_ActivePopup.Lock());

        Ref<FApplicationInstance> application = parentWindow->GetApplication();
        if (!application || !application->GetPlatformBackend()->GetCapabilities().SupportsMultipleNativeSurface)
            return false;

        if (policy == EPopupPolicy::Auto)
            policy = m_DefaultPolicy;

        return policy != EPopupPolicy::PreferOverlay;
    }

} // namespace Fusion
