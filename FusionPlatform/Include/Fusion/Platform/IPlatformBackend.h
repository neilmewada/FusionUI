#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    enum class ETitleBarStyle
    {
        Default = 0,
        NoTitleBar,
        //! @brief Available only on macOS. Falls back to NoTitleBar on other platforms.
        TransparentWithNativeControls,
        //! @brief Available only on macOS. Falls back to NoTitleBar on other platforms.
        ToolBarWithNativeControls,
    };
    FUSION_ENUM_CLASS(ETitleBarStyle);

    struct FNativeChromeMetrics
    {
        // Bounding rect of native window controls (traffic lights) in window-local POINTS
        // (top-left origin, not pixels). All zeros on platforms with no native controls.
        FRect  nativeControlsRect;

        // Height of any opaque native titlebar/toolbar above your content.
        // 0 when FullSizeContentView is used — you own the full window area.
        float  titlebarHeight = 0.0f;
    };

    enum class EPlatformWindowFlags
    {
        None = 0,
        ToolTip = FUSION_BIT(0),
        PopupMenu = FUSION_BIT(1),
        Utility = FUSION_BIT(2),
        NotFocusable = FUSION_BIT(3),
        //! @brief Empty parts of the window are see-through. If the graphics driver can't do that, they are black.
        Transparent = FUSION_BIT(4),
    };
    FUSION_ENUM_CLASS_FLAGS(EPlatformWindowFlags);

    struct FPlatformWindowInfo
    {
        bool Maximised = false;
        bool Fullscreen = false;
        bool Resizable = true;
        bool Hidden = false;
        ETitleBarStyle TitleBarStyle = ETitleBarStyle::Default;

		FDisplayId DisplayId = FDisplayId::NullValue;
        bool OpenCentered = true;
        FVec2i OpenPos = FVec2i();
        EPlatformWindowFlags WindowFlags = EPlatformWindowFlags::None;
        FWindowHandle ParentWindow = FWindowHandle::NullValue;
    };

    struct FPlatformCapabilities
    {
        bool SupportsMultipleNativeSurface = true;
    };

    class FUSIONPLATFORM_API IFPlatformBackend
	{
    public:

        virtual ~IFPlatformBackend() = default;

        virtual FPlatformCapabilities GetCapabilities() = 0;

		// - Lifecycle -

		virtual bool IsInitialized(FInstanceHandle instance) = 0;

        virtual FInstanceHandle InitializeInstance() = 0;

        virtual void Tick() = 0;

        virtual void ShutdownInstance(FInstanceHandle instance) = 0;

		virtual bool IsUserRequestingExit() = 0;

        //! @brief Keeps the app drawing during a live resize. Must only run while pumping or waiting for events.
        virtual void SetContinuousResizeTick([[maybe_unused]] const FDelegate<void()>& tick) {}

        virtual void StartTextInput([[maybe_unused]] FWindowHandle window) {}
        virtual void StopTextInput([[maybe_unused]] FWindowHandle window) {}

        // - Native Handles -

        virtual void* GetNativeWindowHandle(FWindowHandle handle) = 0;

        virtual void* GetNativeDisplayHandle([[maybe_unused]] FWindowHandle handle) { return nullptr; }

		// - Events -

        //! @brief Sleeps until an event arrives or the timeout passes. The event stays queued for PumpEvents().
        virtual void WaitForEvents(u32 timeoutMs) = 0;

        virtual void PumpEvents() = 0;

		virtual void SetInstanceEventSink(FInstanceHandle instance, IFPlatformEventSink* eventSink) = 0;

        virtual void RegisterEventSink(IFPlatformEventSink* eventSink) = 0;
        virtual void DeregisterEventSink(IFPlatformEventSink* eventSink) = 0;

        virtual FVec2 GetGlobalMousePosition() = 0;

        //! @brief True when the pointer is over the given window.
        //! On Wayland the OS only reports pointer coordinates while the pointer is
        //! over one of our surfaces, so callers must ask this before using
        //! GetMousePosition().
        virtual bool IsMouseOverWindow([[maybe_unused]] FWindowHandle window) { return true; }

        //! @brief Pointer position relative to the given window, in window (logical)
        //! pixels.
        //! Wayland has no global cursor position, so GetGlobalMousePosition() stays
        //! at (0,0) there and hit testing must use this instead.
        virtual FVec2 GetMousePosition([[maybe_unused]] FWindowHandle window) = 0;

        //! @brief True when the backend talks to a Wayland compositor.
        //! Wayland exposes neither a global pointer nor screen-space window positions.
        virtual bool IsWayland() { return false; }

        virtual FVec2 GetMouseWheelDelta() = 0;

        virtual bool IsKeyDown(EKeyCode key) = 0;

        virtual bool IsKeyHeld(EKeyCode key) = 0;

        virtual bool IsKeyUp(EKeyCode key) = 0;

        // Returns all keys that transitioned down this tick (excludes repeats).
        virtual TArray<EKeyCode> GetKeysDownThisTick() { return {}; }

        // Returns all keys that transitioned up this tick.
        virtual TArray<EKeyCode> GetKeysUpThisTick() { return {}; }

        // Returns UTF-8 text produced by SDL_EVENT_TEXT_INPUT this tick (may be empty).
        virtual FString GetTextInputThisTick() { return {}; }

        virtual bool IsMouseButtonDown(EMouseButton mouseButton) = 0;

        virtual bool IsMouseButtonUp(EMouseButton mouseButton) = 0;

        virtual int GetMouseButtonClicks(EMouseButton mouseButton) = 0;

        virtual bool IsMouseButtonHeld(EMouseButton mouseButton) = 0;

        //! @brief Tests for presence of ALL of the given modifiers
        virtual bool TestModifiers(EKeyModifier modifier) = 0;

        //! @brief Returns the full current modifier bitmask
        virtual EKeyModifier GetModifierStates() = 0;

		// - Window Management -

		virtual FWindowHandle CreateWindow(FInstanceHandle instance, const FString& title, u32 width, u32 height, const FPlatformWindowInfo& info) = 0;

		virtual void DestroyWindow(FWindowHandle window) = 0;

        virtual ETitleBarStyle GetWindowTitleBarStyle(FWindowHandle window) = 0;

        virtual FVec2i GetWindowSizeInPixels(FWindowHandle window) = 0;

        //! @brief True if the window was created with EPlatformWindowFlags::Transparent.
        virtual bool IsWindowTransparent([[maybe_unused]] FWindowHandle window) { return false; }

        virtual FVec2i GetWindowSize(FWindowHandle window) = 0;

        virtual FVec2i GetWindowPosition(FWindowHandle window) = 0;

        //! @brief Usable area of the monitor at a desktop position, without the taskbar. Empty if unknown.
        virtual FRect GetMonitorWorkArea(FVec2i desktopPosition) = 0;

        //! @brief Moves a window. The position is in screen coordinates, also for popups. Position is in OS units.
        virtual void SetWindowPosition(FWindowHandle window, FVec2i position) = 0;

        //! @brief Resizes a window. The size is in OS units, not pixels.
        virtual void SetWindowSize(FWindowHandle window, FVec2i size) = 0;

        //! @brief The smallest size the user can give a window, in OS units. A window that is smaller grows.
        virtual void SetWindowMinimumSize(FWindowHandle window, FVec2i size) = 0;

        virtual void ShowWindow(FWindowHandle window) = 0;

        virtual f32 GetDpiScaleForWindow(FWindowHandle window) = 0;

        virtual void SetSystemCursor(ESystemCursor cursor) = 0;

	};
    
} // namespace Fusion
