#pragma once

namespace Fusion
{
    class FApplicationInstance;
    class FSurface;
    class FNativeSurface;

    enum class EPopupPolicy
    {
	    Auto,
        PreferOverlay,
        PreferNative
    };
    FUSION_ENUM_CLASS(EPopupPolicy);

    struct FPopupOptions
    {
        //! @brief What the popup opens next to, relative to the parent surface. Use a zero-size rectangle to open at a point.
        FRect Anchor;
        //! @brief Leave an axis at 0 to fit the content.
        FVec2 Size;
        bool BlocksBackground = true;
        bool AcceptsKeyboard = false;
        EPopupPolicy Policy = EPopupPolicy::Auto;
    };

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
        Ref<FSurface> OpenPopup(Ref<FSurface> parent, Ref<FWidget> content, const FPopupOptions& options);

        bool HasBlockingPopup() const;

        //! @brief True if an open popup keeps input away from this surface.
        bool IsBlocked(Ref<FSurface> surface) const;

        void ClosePopup();

        void CloseLastPopup();

        //! @brief Closes the popups opened from inside 'surface', but not 'surface' itself. Does nothing outside the blocking popup.
        //! Returns true if any was open.
        bool CloseChildPopups(Ref<FSurface> surface);

    private:

        bool ShouldOpenNative(Ref<FSurface> parentWindow, bool isNested, EPopupPolicy policy) const;

        //! @brief The area a popup must stay inside: the window for overlays, the monitor for native popups.
        //! The anchor and the result are in UI units, relative to 'parentWindow'.
        static FRect GetPopupBounds(Ref<FNativeSurface> parentWindow, const FRect& anchor, bool isNative);

        //! @brief Returns the requested size, with each axis that is 0 replaced by the size of the content, up to 'maxSize'.
        static FVec2 MeasurePopup(Ref<FSurface> popup, FVec2 requestedSize, FVec2 maxSize);

        //! @brief Returns the popup's top-left corner: below the anchor, or above it if it does not fit and there is more room.
        //! All rectangles must be in the same space. Only 'bounds' differs between overlay and native popups.
        static FVec2 PlacePopup(const FRect& anchor, FVec2 popupSize, const FRect& bounds);

        EPopupPolicy m_DefaultPolicy = EPopupPolicy::Auto;

        // Popups opened from inside this one are its descendants. Weak, because the parent surface owns it.
        WeakRef<FSurface> m_BlockingPopup;

        friend class FApplicationInstance;
    };
    
} // namespace Fusion
