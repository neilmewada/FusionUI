#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#if FUSION_USE_SDL3
#include <Fusion/SDL3Platform.h>
#endif

#if FUSION_USE_VULKAN
#include <Fusion/VulkanRenderer.h>
#endif

namespace Fusion
{
	f32 FApplicationInstance::GetDpiScaleForWindow(FWindowHandle windowHandle)
	{
		return m_PlatformBackend->GetDpiScaleForWindow(windowHandle);
	}

	FVec2i FApplicationInstance::GetWindowSizeInPixels(FWindowHandle windowHandle)
	{
		return m_PlatformBackend->GetWindowSizeInPixels(windowHandle);
	}

	bool FApplicationInstance::Initialize(const FApplicationInstanceDesc& desc)
	{
		m_PlatformBackend = desc.PlatformBackend;
		
#if FUSION_USE_SDL3
		if (!m_PlatformBackend)
		{
			m_PlatformBackendAllocated = true;
			m_PlatformBackend = new FSDL3PlatformBackend();
		}
#endif

		if (!m_PlatformBackend)
		{
			FUSION_LOG_ERROR("Backend", "No platform backend specified and no default available.");
			return false;
		}

		m_RenderBackend = desc.RenderBackend;

#if FUSION_USE_VULKAN
		if (!m_RenderBackend)
		{
			m_RenderBackendAllocated = true;
			m_RenderBackend = new Vulkan::FVulkanRenderBackend(m_PlatformBackend);
		}
#endif

		if (!m_RenderBackend)
		{
			FUSION_LOG_ERROR("Backend", "No render backend specified and no default available.");
			return false;
		}

		m_InstanceHandle = m_PlatformBackend->InitializeInstance();

		if (m_InstanceHandle.IsNull())
		{
			FUSION_LOG_ERROR("Backend", "Failed to initialize platform backend instance.");
			return false;
		}

		m_PlatformBackend->SetInstanceEventSink(m_InstanceHandle, this);

		m_RenderBackend->InitializeInstance(m_InstanceHandle);

		m_RenderCapabilities = m_RenderBackend->GetRenderCapabilities();
		FUSION_ASSERT(m_RenderCapabilities.MinStructuredBufferOffsetAlignment > 0, "Invalid value for MinStructuredBufferOffsetAlignment.");

		m_PlatformCapabilities = m_PlatformBackend->GetCapabilities();

		m_PopupManager = NewObject<FPopupManager>(this);
		m_PopupManager->SetDefaultPopupPolicy(EPopupPolicy::PreferNative);

		m_FontAtlas = NewObject<FFontAtlas>(this, this);
		m_FontAtlas->Initialize();

		m_ImageAtlas = NewObject<FImageAtlas>(this, this);
		m_ImageAtlas->Initialize();

		return true;
	}

	void FApplicationInstance::Shutdown()
	{
		// Close what is still open while the backends and atlases exist, because surfaces need them to clean up.
		auto surfaces = m_Surfaces;
		for (Ref<FSurface> surface : surfaces)
		{
			surface->FinishClose();
		}
		m_Surfaces.Clear();
		m_SurfacesToClose.Clear();

		// Null if Initialize() failed.
		if (m_ImageAtlas)
			m_ImageAtlas->Shutdown();
		m_ImageAtlas = nullptr;

		if (m_FontAtlas)
			m_FontAtlas->Shutdown();
		m_FontAtlas = nullptr;

		if (m_RenderBackend)
		{
			m_RenderBackend->ShutdownInstance(m_InstanceHandle);
		}

		if (m_PlatformBackend)
		{
			m_PlatformBackend->ShutdownInstance(m_InstanceHandle);
		}

		m_InstanceHandle = FInstanceHandle::NullValue;

		if (m_PlatformBackendAllocated)
		{
			delete m_PlatformBackend; m_PlatformBackend = nullptr;
		}

		if (m_RenderBackendAllocated)
		{
			delete m_RenderBackend; m_RenderBackend = nullptr;
		}

		m_PlatformBackendAllocated = m_RenderBackendAllocated = false;

		if (m_PopupManager)
			m_PopupManager->BeginDestroy();
		m_PopupManager = nullptr;
	}

	void FApplicationInstance::Tick()
	{
		ZoneScoped;

		auto curTime = std::chrono::steady_clock::now();
		m_DeltaTime = std::chrono::duration<f32>(curTime - m_PreviousTime).count();

		// - Animation -

		TickAnimations();

		// - Timers -

		for (int i = (int)m_Timers.Size() - 1; i >= 0; --i)
		{
			if (Ref<FTimer> timer = m_Timers[i].Lock())
			{
				timer->Tick(m_DeltaTime);
				continue;
			}

			m_Timers.RemoveAt(i);
		}

		// - Events -

		Ref<FSurface> capture = m_CaptureSurface.Lock();
		if (capture.IsValid() && capture->GetNativeSurface().IsNull())
		{
			// The surface was removed from its window while the mouse was held, so it can no longer receive input.
			m_CaptureSurface = nullptr;
			capture = nullptr;
		}

		Ref<FNativeSurface> mouseWindow = capture.IsValid() ? capture->GetNativeSurface() : m_MouseWindow.Lock();

		FWindowHandle mouseWindowHandle = mouseWindow.IsValid() ? mouseWindow->GetWindowHandle() : FWindowHandle();

		m_PrevWindowMousePos = m_WindowMousePos;
		m_bMouseOverWindow = capture.IsValid() || (!mouseWindowHandle.IsNull() && m_PlatformBackend->IsMouseOverWindow(mouseWindowHandle));
		if (m_bMouseOverWindow)
			m_WindowMousePos = m_PlatformBackend->GetMousePosition(mouseWindowHandle);
		m_WheelDelta = m_PlatformBackend->GetMouseWheelDelta();

		constexpr EMouseButton kMouseButtons[] = {
			EMouseButton::Left, EMouseButton::Right, EMouseButton::Middle,
			EMouseButton::Button4, EMouseButton::Button5
		};

		bool anyButtonPressed = false; // Went down this tick
		bool anyButtonHeld = false;

		for (EMouseButton button : kMouseButtons)
		{
			anyButtonPressed |= IsMouseButtonDown(button);
			anyButtonHeld |= IsMouseButtonHeld(button);
		}

		Ref<FSurface> mouseSurface = nullptr;
		
		if (mouseWindow.IsValid() && m_bMouseOverWindow)
		{
			mouseSurface = mouseWindow->HitTestSurface(m_WindowMousePos);
		}

		if (capture.IsValid())
		{
			mouseSurface = capture;
		}
		else if (m_PopupManager->IsBlocked(mouseSurface))
		{
			if (anyButtonPressed)
				m_PopupManager->ClosePopup();

			// Also ends the hover on the widget that opened the popup.
			mouseSurface = nullptr;
		}
		else if (anyButtonPressed)
		{
			m_PopupManager->CloseChildPopups(mouseSurface);
		}

		// Positions are window-relative, so a delta across two windows is meaningless.
		Ref<FSurface> prevMouseSurface = m_MouseSurface.Lock();
		if (!prevMouseSurface || prevMouseSurface->GetWindowHandle() != mouseWindowHandle)
		{
			m_PrevWindowMousePos = m_WindowMousePos;
		}

		if (prevMouseSurface && prevMouseSurface != mouseSurface)
		{
			prevMouseSurface->OnMouseLeftSurface();
		}

		m_MouseSurface = mouseSurface;

		// The surface that gets the press keeps the mouse until every button is released.
		if (capture.IsNull() && mouseSurface.IsValid() && anyButtonPressed)
		{
			m_CaptureSurface = mouseSurface;

			if (mouseSurface->AcceptsKeyboard())
			{
				mouseWindow->m_FocusedSurface = mouseSurface;

				// Before the dispatch, so the old widget loses focus before the pressed one gains it.
				UpdateKeyboardSurface();
			}
		}

		if (mouseSurface.IsValid())
		{
			mouseSurface->DispatchMouseEvents();
		}

		// Must be after the dispatch, so that the captured surface receives the release.
		if (!anyButtonHeld)
		{
			m_CaptureSurface = nullptr;
		}

		// Before the keyboard update, so closing a surface hands the keyboard back in this tick.
		CloseQueuedSurfaces();

		// Again after the dispatch, in case the active window changed or a surface was removed.
		UpdateKeyboardSurface();

		const bool escapeClosesPopup = m_PopupManager->HasBlockingPopup() && IsKeyDown(EKeyCode::Escape);

		if (Ref<FSurface> keyboardSurface = m_KeyboardSurface.Lock(); keyboardSurface && !m_PopupManager->IsBlocked(keyboardSurface))
		{
			keyboardSurface->DispatchKeyEvents();
		}

		// After the dispatch, so a text input in the popup cancels its edit. Closing it first would submit the text.
		if (escapeClosesPopup)
			m_PopupManager->CloseLastPopup();

		// Again, for surfaces closed by a key.
		CloseQueuedSurfaces();

		// - Tick Surface -

		for (Ref<FSurface> surface : m_Surfaces)
		{
			surface->TickSurface();
		}

		m_RenderBackend->SetFontAtlas(m_InstanceHandle, m_FontAtlas->GetHandle());
		m_RenderBackend->SetImageAtlas(m_InstanceHandle, m_ImageAtlas->GetHandle());

		m_PreviousTime = MoveTemp(curTime);
	}

	void FApplicationInstance::TickAnimations()
	{
		// Copied first, because a callback may start or replace animations.
		for (auto& [ownerUuid, animationsBySlot] : m_AnimationSlotsByWidget)
		{
			for (auto& [slot, animation] : animationsBySlot)
				m_AnimationsThisTick.Add({ ownerUuid, slot, animation });
		}

		for (FAnimationEntry& entry : m_AnimationsThisTick)
		{
			if (entry.Animation->IsOwnerValid())
			{
				entry.Animation->Tick(m_DeltaTime);

				const EAnimationState state = entry.Animation->GetState();
				if (state != EAnimationState::Completed && state != EAnimationState::Idle)
					continue;
			}

			RemoveAnimation(entry);
		}

		m_AnimationsThisTick.Clear();
	}

	void FApplicationInstance::RemoveAnimation(const FAnimationEntry& entry)
	{
		auto ownerIt = m_AnimationSlotsByWidget.Find(entry.OwnerUuid);
		if (ownerIt == m_AnimationSlotsByWidget.end())
			return;

		// A newer animation may be using the slot by now.
		auto slotIt = ownerIt->second.Find(entry.Slot);
		if (slotIt == ownerIt->second.end() || slotIt->second != entry.Animation)
			return;

		ownerIt->second.Remove(entry.Slot);
		if (ownerIt->second.IsEmpty())
			m_AnimationSlotsByWidget.Remove(entry.OwnerUuid);

		entry.Animation->BeginDestroy();
	}

	Ref<FNativeSurface> FApplicationInstance::OpenWindow(const FString& title, FVec2i size, Ref<FWidget> content, const FPlatformWindowInfo& info)
	{
		Ref<FNativeSurface> nativeSurface = NewObject<FNativeSurface>(this, title, size, info);
		nativeSurface->SetName(title);
		
		nativeSurface->m_Application = Ref(this);

		if (!AddSurface(nativeSurface))
			return nullptr;

		nativeSurface->SetOwningWidget(content);

		return nativeSurface;
	}

	bool FApplicationInstance::AddSurface(Ref<FSurface> surface)
	{
		if (m_Surfaces.Contains(surface))
			return true;

		if (!surface->Initialize())
		{
			// NewObject() attached it to this application, which would keep it alive.
			DetachSubobject(surface);
			return false;
		}

		m_Surfaces.Add(surface);

		return true;
	}

	FRenderTargetHandle FApplicationInstance::AcquireWindowRenderTarget(FWindowHandle window)
	{
		return m_RenderBackend->AcquireWindowRenderTarget(m_InstanceHandle, window);
	}

	void FApplicationInstance::ReleaseRenderTarget(FRenderTargetHandle renderTarget)
	{
		m_RenderBackend->ReleaseRenderTarget(m_InstanceHandle, renderTarget);
	}

	void FApplicationInstance::SubmitSnapshot(FRenderTargetHandle renderTarget, IntrusivePtr<FRenderSnapshot> snapshot)
	{
		m_RenderBackend->SubmitSnapshot(renderTarget, snapshot);
	}

	Ref<FSurface> FApplicationInstance::OpenPopup(Ref<FSurface> parent, Ref<FWidget> content, const FPopupOptions& options)
	{
		return m_PopupManager->OpenPopup(parent, content, options);
	}

	void FApplicationInstance::SetRootTheme(Ref<FTheme> theme)
	{
		if (m_RootTheme == theme)
			return;

		m_RootTheme = theme;

		RefreshStyleRecursively();
	}

	void FApplicationInstance::RefreshStyleRecursively()
	{
		for (Ref<FSurface> surface : m_Surfaces)
		{
			surface->RefreshStyleRecursively();
		}
	}

	void FApplicationInstance::PlayAnimation(Ref<FAnimation> animation, Ref<FObject> owner, FName slot)
	{
		if (!animation.IsValid() || !owner.IsValid())
			return;

		FUuid ownerUuid = owner->GetUuid();

		// Stop and destroy any existing animation on this slot
		auto ownerIt = m_AnimationSlotsByWidget.Find(ownerUuid);
		if (ownerIt != m_AnimationSlotsByWidget.end())
		{
			auto slotIt = ownerIt->second.Find(slot);
			if (slotIt != ownerIt->second.end())
			{
				slotIt->second->Stop();
				slotIt->second->BeginDestroy();
				ownerIt->second.Remove(slot);
			}
		}

		animation->Play();

		m_AnimationSlotsByWidget[ownerUuid][slot] = animation;
	}

	Ref<FAnimation> FApplicationInstance::FindAnimation(Ref<FObject> owner, FName slot)
	{
		if (!owner.IsValid())
			return nullptr;

		auto ownerIt = m_AnimationSlotsByWidget.Find(owner->GetUuid());
		if (ownerIt == m_AnimationSlotsByWidget.end())
			return nullptr;

		auto slotIt = ownerIt->second.Find(slot);
		return slotIt != ownerIt->second.end() ? slotIt->second : nullptr;
	}

	void FApplicationInstance::TerminateAnimation(Ref<FObject> owner, FName slot, bool complete)
	{
		if (!owner.IsValid())
			return;

		FUuid ownerUuid = owner->GetUuid();

		auto ownerIt = m_AnimationSlotsByWidget.Find(ownerUuid);
		if (ownerIt == m_AnimationSlotsByWidget.end())
			return;

		auto slotIt = ownerIt->second.Find(slot);
		if (slotIt == ownerIt->second.end())
			return;

		Ref<FAnimation>& animation = slotIt->second;

		if (complete)
			animation->Apply(1.0f);

		animation->Stop(); // The next tick removes it
	}

	void FApplicationInstance::TerminateAllAnimations(Ref<FObject> owner, bool complete)
	{
		if (!owner.IsValid())
			return;

		FUuid ownerUuid = owner->GetUuid();

		auto ownerIt = m_AnimationSlotsByWidget.Find(ownerUuid);
		if (ownerIt == m_AnimationSlotsByWidget.end())
			return;

		for (auto& [slot, animation] : ownerIt->second)
		{
			if (complete)
				animation->Apply(1.0f);

			animation->Stop(); // The next tick removes it
		}
	}

	void FApplicationInstance::RegisterTimer(Ref<FTimer> timer)
	{
		m_Timers.Add(timer);
	}

	void FApplicationInstance::DeregisterTimer(Ref<FTimer> timer)
	{
		m_Timers.Remove(timer);
	}

	void FApplicationInstance::SetActiveCursor(FCursor cursor)
	{
		m_ActiveCursor = MoveTemp(cursor);
		ApplyCursor();
	}

	void FApplicationInstance::PushCursorOverride(const FCursor& cursor)
	{
		m_CursorOverrideStack.Add(cursor);
		ApplyCursor();
	}

	void FApplicationInstance::PopCursorOverride()
	{
		if (m_CursorOverrideStack.IsEmpty())
			return;

		m_CursorOverrideStack.Pop();
		ApplyCursor();
	}

	void FApplicationInstance::ApplyCursor()
	{
		FCursor toApply = m_CursorOverrideStack.IsEmpty()
			? m_ActiveCursor
			: m_CursorOverrideStack.Last();

		if (toApply.IsSystemCursor())
		{
			m_PlatformBackend->SetSystemCursor(toApply.GetSystemCursor());
		}
		else
		{
			m_PlatformBackend->SetSystemCursor(ESystemCursor::Default);
		}
	}

	void FApplicationInstance::UpdateKeyboardSurface()
	{
		Ref<FSurface> newSurface = nullptr;

		if (Ref<FNativeSurface> window = m_ActiveWindow.Lock(); window.IsValid() && !window->IsClosing())
		{
			newSurface = window->GetFocusedSurface();

			// Nothing was pressed yet, or the surface is closing or was removed from this window.
			if (newSurface.IsNull() || newSurface->IsClosing() || newSurface->GetNativeSurface() != window)
				newSurface = window;
		}

		Ref<FSurface> oldSurface = m_KeyboardSurface.Lock();
		if (newSurface == oldSurface)
			return;

		m_KeyboardSurface = newSurface;

		// Lost must come first: text input is a per-window switch, so the old widget
		// would otherwise turn it off after the new one turned it on.
		if (oldSurface)
			oldSurface->OnKeyboardLost();
		if (newSurface)
			newSurface->OnKeyboardGained();
	}

	void FApplicationInstance::CloseQueuedSurfaces()
	{
		// Closing notifies widgets, which may close more surfaces.
		while (!m_SurfacesToClose.IsEmpty())
		{
			TArray<Ref<FSurface>> surfaces = MoveTemp(m_SurfacesToClose);
			m_SurfacesToClose.Clear();

			for (Ref<FSurface> surface : surfaces)
			{
				surface->FinishClose();
			}
		}
	}

	void FApplicationInstance::OnWindowDestroyed(FWindowHandle window)
	{
		if (!m_NativeSurfacesByWindow.Contains(window))
			return;

		Ref<FNativeSurface> nativeSurface = m_NativeSurfacesByWindow[window].Lock();
		if (!nativeSurface)
			return;

		if (m_MouseWindow == nativeSurface)
		{
			m_MouseWindow = nullptr;
		}

		if (m_ActiveWindow == nativeSurface)
		{
			m_ActiveWindow = nullptr;
		}

		// Must be before Shutdown(), while the captured surface is still linked to its window.
		if (Ref<FSurface> capture = m_CaptureSurface.Lock(); capture.IsValid() && capture->GetNativeSurface() == nativeSurface)
		{
			m_CaptureSurface = nullptr;
		}
		
		nativeSurface->Shutdown();

		DeregisterNativeSurface(window);
		m_Surfaces.Remove(nativeSurface);

		DetachSubobject(nativeSurface);
	}

	void FApplicationInstance::OnWindowCloseRequested(FWindowHandle window)
	{
		if (!m_NativeSurfacesByWindow.Contains(window))
			return;

		Ref<FNativeSurface> nativeSurface = m_NativeSurfacesByWindow[window].Lock();
		if (!nativeSurface)
			return;

		nativeSurface->Close();
	}

	void FApplicationInstance::OnWindowResized(FWindowHandle window, [[maybe_unused]] u32 newWidth, [[maybe_unused]] u32 newHeight)
	{
		NotifyWindowResize(window);
	}

	void FApplicationInstance::OnWindowMaximized(FWindowHandle window)
	{
		NotifyWindowResize(window);
	}

	void FApplicationInstance::OnWindowMinimized(FWindowHandle window)
	{
		NotifyWindowResize(window);
	}

	void FApplicationInstance::OnWindowRestored(FWindowHandle window)
	{
		NotifyWindowResize(window);
	}

	void FApplicationInstance::OnWindowKeyboardFocusChanged(FWindowHandle window, bool gotFocus)
	{
		auto it = m_NativeSurfacesByWindow.Find(window);
		if (it == m_NativeSurfacesByWindow.End() || it->second.IsNull())
			return;

		if (gotFocus)
		{
			m_ActiveWindow = it->second;

			if (Ref<FNativeSurface> surface = m_ActiveWindow.Lock())
			{
				FUSION_LOG_INFO("Debug", "Keyboard focus: {}", surface->GetName());
			}
		}
		else if (m_ActiveWindow == it->second)
		{
			// Another window may have gained focus already, so only clear our own.
			m_ActiveWindow = nullptr;
		}
	}

	void FApplicationInstance::OnWindowMouseFocusChanged(FWindowHandle window, bool gotFocus)
	{
		if (!gotFocus)
			return;

		auto it = m_NativeSurfacesByWindow.Find(window);
		if (it == m_NativeSurfacesByWindow.End() || it->second.IsNull())
			return;

		m_MouseWindow = it->second;
	}

	void FApplicationInstance::OnWindowDisplayChanged(FWindowHandle window, FDisplayId displayId)
	{
		f32 scale = GetDpiScaleForWindow(window);
		FUSION_LOG_INFO("Application", "OnWindowDisplayChanged called: {} ; {}", displayId.Get(), scale);
	}

	void FApplicationInstance::NotifyWindowResize(FWindowHandle window)
	{
		auto it = m_NativeSurfacesByWindow.Find(window);
		if (it != m_NativeSurfacesByWindow.End() && it->second != nullptr)
		{
			if (Ref<FNativeSurface> surface = it->second.Lock())
			{
				surface->OnWindowResized();
			}
		}
	}

	void FApplicationInstance::RegisterNativeSurface(Ref<FNativeSurface> surface)
	{
		if (!surface)
			return;

		auto windowHandle = surface->GetWindowHandle();
		if (windowHandle.IsNull())
			return;

		m_NativeSurfacesByWindow[windowHandle] = surface;
	}

	void FApplicationInstance::DeregisterNativeSurface(FWindowHandle windowHandle)
	{
		if (windowHandle.IsNull())
			return;

		m_NativeSurfacesByWindow.Remove(windowHandle);
	}

} // namespace Fusion
