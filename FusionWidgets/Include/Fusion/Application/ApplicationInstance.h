#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT


namespace Fusion
{
	class FImageAtlas;
	class FFontAtlas;
	class FAnimation;
	class FWidget;
	class FSurface;
	class FNativeSurface;
	class FPopupManager;
	class FTheme;
	class FTimer;
	struct FPopupOptions;

	FUSION_SIGNAL_TYPE(FVoidSignal);

	struct FApplicationInstanceDesc
	{
		IFPlatformBackend* PlatformBackend = nullptr;
		IFRenderBackend*   RenderBackend   = nullptr;
	};

	class FUSIONWIDGETS_API FApplicationInstance : public FObject, public IFPlatformEventSink
	{
		FUSION_CLASS(FApplicationInstance, FObject)
	public:

		FApplicationInstance(FName name) : FObject(name) {}

		// - Public API -

		f32    GetDpiScaleForWindow(FWindowHandle windowHandle);
		FVec2i GetWindowSizeInPixels(FWindowHandle windowHandle);

		IFPlatformBackend* GetPlatformBackend() const { return m_PlatformBackend; }
		IFRenderBackend*   GetRenderBackend()   const { return m_RenderBackend; }

		// - Input State -

		FVec2 GetWindowMousePos()     const { return m_WindowMousePos; }
		FVec2 GetPrevWindowMousePos() const { return m_PrevWindowMousePos; }
		FVec2 GetMouseWheelDelta()    const { return m_WheelDelta; }

		//! @brief Whether the pointer is over the focused window. Wayland does not
		//! report pointer positions outside the surface, so surfaces must consult
		//! this before hit testing with the last known position.
		bool  IsMouseOverWindow() const { return m_bMouseOverWindow; }

		bool 		 IsKeyDown(EKeyCode key)                { return m_PlatformBackend->IsKeyDown(key); }
		bool 		 IsKeyUp(EKeyCode key)                  { return m_PlatformBackend->IsKeyUp(key); }
		bool 		 IsMouseButtonDown(EMouseButton btn)    { return m_PlatformBackend->IsMouseButtonDown(btn); }
		bool 		 IsMouseButtonUp(EMouseButton btn)      { return m_PlatformBackend->IsMouseButtonUp(btn); }
		bool 		 IsMouseButtonHeld(EMouseButton btn)    { return m_PlatformBackend->IsMouseButtonHeld(btn); }
		int  		 GetMouseButtonClicks(EMouseButton btn) { return m_PlatformBackend->GetMouseButtonClicks(btn); }
		bool         TestModifiers(EKeyModifier modifier)   { return m_PlatformBackend->TestModifiers(modifier); }
		EKeyModifier GetKeyModifiers()                      { return m_PlatformBackend->GetModifierStates(); }

		// - Window API -

		FVec2i GetWindowPosition(FWindowHandle window) const { return m_PlatformBackend->GetWindowPosition(window); }

	    ETitleBarStyle GetWindowTitleBarStyle(FWindowHandle window) const { return m_PlatformBackend->GetWindowTitleBarStyle(window); }

		// - Lifecycle -

		bool Initialize(const FApplicationInstanceDesc& desc);
		void Shutdown();
		void Tick();

		// - Surface -

		//! @brief Returns null if the window could not be created.
		Ref<FNativeSurface> OpenWindow(const FString& title, FVec2i size, Ref<FWidget> content, const FPlatformWindowInfo& info = {});

		//! @brief Returns false if the surface could not be initialized. It is not added then.
		bool AddSurface(Ref<FSurface> surface);

		//! @brief Whether any top-level surface is open. Child surfaces close with their parent, so they do not count.
		bool HasOpenSurfaces() const { return !m_Surfaces.IsEmpty(); }

		// - Exit -

		//! @brief Asks the application to exit after the current tick, whatever is still open.
		//! Safe to call from widgets. Whoever runs the main loop must check IsExitRequested().
		void RequestExit() { m_ExitRequested = true; }

		bool IsExitRequested() const { return m_ExitRequested; }

		FInstanceHandle            GetInstanceHandle()       const { return m_InstanceHandle; }
		FPlatformCapabilities	   GetPlatformCapabilities() const { return m_PlatformCapabilities; }
		FRenderBackendCapabilities GetRenderCapabilities()   const { return m_RenderCapabilities; }

		// - Render Target -

		FRenderTargetHandle AcquireWindowRenderTarget(FWindowHandle window);
		void                ReleaseRenderTarget(FRenderTargetHandle renderTarget);
		void                SubmitSnapshot(FRenderTargetHandle renderTarget, IntrusivePtr<FRenderSnapshot> snapshot);

		// - Popup -

		Ref<FPopupManager> GetPopupManager() const { return m_PopupManager; }

		Ref<FSurface> OpenPopup(Ref<FSurface> parent, Ref<FWidget> content, const FPopupOptions& options);

		// - Theme -

		Ref<FTheme> GetTheme() const { return m_RootTheme; }

		void SetRootTheme(Ref<FTheme> theme);

		void RefreshStyleRecursively();

		// - Animation -

		void PlayAnimation(Ref<FAnimation> animation, Ref<FObject> owner, FName slot);

		//! @brief Null if there is none. Finished and terminated animations are removed on the next tick at the latest.
		Ref<FAnimation> FindAnimation(Ref<FObject> owner, FName slot);

		void TerminateAnimation(Ref<FObject> owner, FName slot, bool complete = false);

		void TerminateAllAnimations(Ref<FObject> owner, bool complete = false);

		// - Atlas -

		Ref<FFontAtlas>  GetFontAtlas()  const { return m_FontAtlas; }
		Ref<FImageAtlas> GetImageAtlas() const { return m_ImageAtlas; }

		// - Timer -

		void RegisterTimer(Ref<FTimer> timer);
		void DeregisterTimer(Ref<FTimer> timer);

		// - Cursor -
		
		void SetActiveCursor(FCursor cursor);

		void PushCursorOverride(const FCursor& cursor);
		void PopCursorOverride();

	protected:

		void ApplyCursor();

		//! @brief Finds the surface that should receive key events, and notifies the
		//! old and new surfaces if it changed since the last call.
		void UpdateKeyboardSurface();

		//! @brief Finishes every pending FSurface::Close(). Must not be called while dispatching events.
		void CloseQueuedSurfaces();

		void OnWindowDestroyed(FWindowHandle window) override;
		void OnWindowResized(FWindowHandle window, u32 newWidth, u32 newHeight) override;
		void OnWindowMaximized(FWindowHandle window) override;
		void OnWindowMinimized(FWindowHandle window) override;
		void OnWindowRestored(FWindowHandle window) override;
		void OnWindowCloseRequested(FWindowHandle window) override;

		void OnWindowKeyboardFocusChanged(FWindowHandle window, bool gotFocus) override;
		void OnWindowMouseFocusChanged(FWindowHandle window, bool gotFocus) override;

		void OnWindowDisplayChanged(FWindowHandle window, FDisplayId displayId) override;

		void NotifyWindowResize(FWindowHandle window);

		FInstanceHandle m_InstanceHandle = FInstanceHandle::NullValue;

		bool m_ExitRequested = false;

		TArray<Ref<FSurface>>							 m_Surfaces;
		TArray<Ref<FSurface>>							 m_SurfacesToClose;
		THashMap<FWindowHandle, WeakRef<FNativeSurface>> m_NativeSurfacesByWindow;

		Ref<FTheme> m_RootTheme;

		FVec2 m_WindowMousePos;
		FVec2 m_PrevWindowMousePos;
		bool  m_bMouseOverWindow = false;
		FVec2 m_WheelDelta;

		f32 m_DeltaTime = 0.0f;
		std::chrono::steady_clock::time_point m_PreviousTime = std::chrono::steady_clock::now();

		THashMap<FUuid, THashMap<FName, Ref<FAnimation>>> m_AnimationSlotsByWidget;

		struct FAnimationEntry
		{
			FUuid OwnerUuid;
			FName Slot;
			Ref<FAnimation> Animation;
		};

		void TickAnimations();
		void RemoveAnimation(const FAnimationEntry& entry);

		// Only filled during TickAnimations(). Kept to reuse its memory.
		TArray<FAnimationEntry> m_AnimationsThisTick;

		// - Atlases

		Ref<FFontAtlas> m_FontAtlas;
		Ref<FImageAtlas> m_ImageAtlas;

		TArray<WeakRef<FTimer>> m_Timers;

		// - Cursor -

		FCursor m_ActiveCursor;
		TArray<FCursor> m_CursorOverrideStack;

		// - Input Routing -

		WeakRef<FNativeSurface> m_MouseWindow;
		WeakRef<FNativeSurface> m_ActiveWindow;
		WeakRef<FSurface> m_CaptureSurface;
		WeakRef<FSurface> m_MouseSurface;
		WeakRef<FSurface> m_KeyboardSurface;

		// - Popup -

		Ref<FPopupManager> m_PopupManager;

	private:

		void RegisterNativeSurface(Ref<FNativeSurface> surface);
		void DeregisterNativeSurface(FWindowHandle windowHandle);

		bool               m_PlatformBackendAllocated = false;
		IFPlatformBackend* m_PlatformBackend          = nullptr;

		bool             m_RenderBackendAllocated = false;
		IFRenderBackend* m_RenderBackend          = nullptr;

		FPlatformCapabilities	   m_PlatformCapabilities{};
		FRenderBackendCapabilities m_RenderCapabilities{};

		friend class FSurface;
		friend class FNativeSurface;
	};

} // namespace Fusion
