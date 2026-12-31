#pragma once

namespace Fusion
{
    class FApplicationInstance;
    class FSurface;
    class FNativeSurface;
    class FPopup;

    enum class EPopupPolicy
    {
	    Auto,
        PreferOverlay,
        PreferNative
    };
    FUSION_ENUM_CLASS(EPopupPolicy);

    //! @brief The side of the anchor a popup opens on. It uses the opposite side if it does not fit and there is more room.
    enum class EPopupPlacement
    {
        Below,
        Right
    };
    FUSION_ENUM_CLASS(EPopupPlacement);

    class FUSIONWIDGETS_API FPopupManager : public FObject
    {
        FUSION_CLASS(FPopupManager, FObject)
    protected:

        FPopupManager();

    public:

        EPopupPolicy GetDefaultPopupPolicy() const { return m_DefaultPolicy; }

        void SetDefaultPopupPolicy(EPopupPolicy policy) { m_DefaultPolicy = policy; }

        //! @brief Opens a popup owned by 'parent'. A blocking popup closes the blocking one that is already open. Returns null on failure.
        //! Opening from inside a popup keeps that popup open, and closes together with it.
        Ref<FSurface> OpenPopup(Ref<FSurface> parent, Ref<FPopup> popup, const FRect& surfaceAnchor);

        bool HasBlockingPopup() const;

        //! @brief True if an open popup keeps input away from this surface.
        bool IsBlocked(Ref<FSurface> surface) const;

        void ClosePopup();

        void CloseLastPopup();

        //! @brief Closes the popups opened from inside 'surface', but not 'surface' itself. Does nothing outside the blocking popup.
        //! 'pressedAt' is for a mouse press in 'surface': a popup whose anchor is there stays open, so the anchor can decide.
        void CloseChildPopups(Ref<FSurface> surface, std::optional<FVec2> pressedAt = {});

    private:

        bool ShouldOpenNative(Ref<FSurface> parentWindow, bool isNested, EPopupPolicy policy) const;

        //! @brief The area a popup must stay inside: the window for overlays, the monitor for native popups.
        //! The anchor and the result are in UI units, relative to 'parentWindow'.
        static FRect GetPopupBounds(Ref<FNativeSurface> parentWindow, const FRect& anchor, bool isNative);

        //! @brief Returns the requested size, with each axis that is 0 replaced by the size of the content, up to 'maxSize'.
        static FVec2 MeasurePopup(Ref<FSurface> popup, FVec2 requestedSize, FVec2 maxSize);

        //! @brief Returns the popup's top-left corner.
        //! All rectangles must be in the same space. Only 'bounds' differs between overlay and native popups.
        static FVec2 PlacePopup(const FRect& anchor, FVec2 popupSize, const FRect& bounds, EPopupPlacement placement);

        EPopupPolicy m_DefaultPolicy = EPopupPolicy::Auto;

        // Popups opened from inside this one are its descendants. Weak, because the parent surface owns it.
        WeakRef<FSurface> m_BlockingPopup;

        friend class FApplicationInstance;
    };
    
} // namespace Fusion
