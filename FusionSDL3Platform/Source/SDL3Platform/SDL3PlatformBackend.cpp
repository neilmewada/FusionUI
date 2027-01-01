#include "Fusion/SDL3Platform.h"
#include "PAL/SDL3Platform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FPlatformCapabilities FSDL3PlatformBackend::GetCapabilities()
	{
		return {
#if FUSION_PLATFORM_DESKTOP
			.SupportsMultipleNativeSurface = true,
#else
			.SupportsMultipleNativeSurface = false,
#endif
		};
	}

	bool FSDL3PlatformBackend::IsInitialized(FInstanceHandle instance)
	{
		return m_Instances.Contains(instance);
	}

	bool SDLEventWatch(void* userdata, SDL_Event* event)
	{
		FSDL3PlatformBackend* backend = (FSDL3PlatformBackend*)userdata;
		// SDL reports a new size before it updates the scale, so the scale needs its own update.
		if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event->type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED)
		{
			FWindowHandle windowId = event->window.windowID;
			backend->ProcessWindowResizeEvent(windowId);

			if (backend->m_CanResizeTick)
			{
				backend->m_CanResizeTick = false; // The tick itself may open or resize a window
				backend->m_ContinuousResizeTick.ExecuteIfBound();
				backend->m_CanResizeTick = true;
			}
		}
		return true;
	}

	FInstanceHandle FSDL3PlatformBackend::InitializeInstance()
	{
		if (m_InitFailed)
		{
			return FInstanceHandle::NullValue;
		}

		if (!m_IsInitialized)
		{
			SDL_SetHint(SDL_HINT_APP_NAME, "Fusion Application");

			SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");

#if FUSION_PLATFORM_MAC
			SDL_SetHint(SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "1");
			SDL_SetHint(SDL_HINT_MAC_SCROLL_MOMENTUM, "1");
#endif

#if FUSION_PLATFORM_LINUX
			// Prefer Wayland when the session provides it, and stay on whatever SDL picks
			// otherwise, so X11-only sessions still get a window.
			const char* waylandDisplay = SDL_getenv("WAYLAND_DISPLAY");
			if (waylandDisplay != nullptr && waylandDisplay[0] != '\0')
				SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "wayland");
#endif

			SDL_SetHint("SDL_BORDERLESS_WINDOWED_STYLE", "1");
			SDL_SetHint("SDL_BORDERLESS_RESIZABLE_STYLE", "1");

			// The application decides when to exit. SDL ignores child windows when counting, so
			// closing a dialog could quit the whole app.
			SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");

			if (!SDL_Init(SDL_INIT_VIDEO))
			{
				FUSION_LOG_ERROR("SDL3Platform", "Failed to start SDL: {}", SDL_GetError());
				m_InitFailed = true;
				return FInstanceHandle::NullValue;
			}

			SDL_AddEventWatch(SDLEventWatch, this);

			for (int i = (int)ESystemCursor::Default; i < (int)ESystemCursor::COUNT; i++)
			{
				ESystemCursor cursor = (ESystemCursor)i;

				SDL_Cursor* sdlCursor = SDL_CreateSystemCursor((SDL_SystemCursor)cursor);

				m_SystemCursors[cursor] = sdlCursor;
			}

			m_IsInitialized = true;
			m_UserRequestedExit = false;
		}

		if (m_InstanceCounter == FInstanceHandle::NullValue)
		{
			m_InstanceCounter = 0;
		}
		else
		{
			m_InstanceCounter = m_InstanceCounter.Get() + 1;
		}

		FInstanceHandle handle = m_InstanceCounter;

		m_Instances[handle] = FSDL3InstanceData{
			handle
		};

		return handle;
	}

	void FSDL3PlatformBackend::ShutdownInstance(FInstanceHandle instance)
	{
		if (!m_Instances.Contains(instance))
		{
			return;
		}

		m_Instances.Remove(instance);

		if (m_Instances.IsEmpty())
		{
			m_IsInitialized = false;

			for (auto [cursorType, cursor] : m_SystemCursors)
			{
				SDL_DestroyCursor(cursor);
			}
			m_SystemCursors.Clear();

			SDL_RemoveEventWatch(SDLEventWatch, this);

			SDL_Quit();
		}
	}

	void FSDL3PlatformBackend::Tick()
	{
		auto now = std::chrono::high_resolution_clock::now();
		m_CurTime = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_StartTime).count();

		SDL_GetMouseState(&m_MousePosition.x, &m_MousePosition.y);
		SDL_GetGlobalMouseState(&m_GlobalMousePosition.x, &m_GlobalMousePosition.y);

		m_InputState.windowHandle = m_InputWindowHandle;
		m_InputState.keysDownThisTick     = m_KeysDownThisTick;
		m_InputState.keysUpThisTick       = m_KeysUpThisTick;
		m_InputState.keyRepeatThisTick    = m_KeyRepeatThisTick;
		m_InputState.keyStates = m_KeyStates;
		m_InputState.modifierStates = m_ModifierStates;
		//inputState.keyStatesDelayed = keyStatesDelayed;
		m_InputState.mouseButtonStates = m_MouseButtonStates;
		m_InputState.mouseButtonsDownThisTick = m_MouseButtonsDownThisTick;
		m_InputState.mouseButtonsUpThisTick = m_MouseButtonsUpThisTick;
		m_InputState.mousePosition = m_MousePosition;
		m_InputState.globalMousePosition = m_GlobalMousePosition;
		m_InputState.mouseDelta = m_GlobalMousePosition - m_PrevGlobalMousePosition;
		m_InputState.wheelDelta = m_WheelDelta;
		m_InputState.curTime = m_CurTime;

		// Reset temp values
		m_PrevGlobalMousePosition = m_GlobalMousePosition;
		m_WheelDelta = FVec2();

		m_InputState.textInput = MoveTemp(m_TextInput);
		m_TextInput = {};

		m_KeysDownThisTick.Clear();
		m_KeysUpThisTick.Clear();
		m_KeyRepeatThisTick.Clear();
		m_MouseButtonsDownThisTick.Clear();
		m_MouseButtonsUpThisTick.Clear();
		m_FocusGainedWindows.Clear();
		m_FocusLostWindows.Clear();
	}

	void* FSDL3PlatformBackend::GetNativeDisplayHandle([[maybe_unused]] FWindowHandle handle)
	{
#if FUSION_PLATFORM_LINUX
		if (m_WindowsByHandle.Contains(handle))
		{
			FSDL3PlatformWindow* platformWindow = m_WindowsByHandle[handle];
			if (platformWindow)
			{
				SDL_PropertiesID props = SDL_GetWindowProperties(platformWindow->GetSdlHandle());
				void* display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
				if (display)
					return display;
				display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
				if (display)
					return display;
			}
		}
		return SDL_GetPointerProperty(SDL_GetGlobalProperties(), SDL_PROP_GLOBAL_VIDEO_WAYLAND_WL_DISPLAY_POINTER, nullptr);
#else
		return nullptr;
#endif
	}

	void* FSDL3PlatformBackend::GetNativeWindowHandle(FWindowHandle handle)
	{
		if (!m_WindowsByHandle.Contains(handle))
			return nullptr;

		FSDL3PlatformWindow* platformWindow = m_WindowsByHandle[handle];
		if (!platformWindow)
			return nullptr;

		SDL_Window* sdlWindow = platformWindow->GetSdlHandle();

		SDL_PropertiesID props = SDL_GetWindowProperties(sdlWindow);

#if FUSION_PLATFORM_WINDOWS
		return SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#elif FUSION_PLATFORM_MAC
		return SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
#elif FUSION_PLATFORM_LINUX
		{
			void* surface = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
			if (surface)
				return surface;
			// X11: Window (XID) is an unsigned long — return it as void*
			return (void*)(uintptr_t)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
		}
#else
		#error Platform Not Supported
#endif
	}

	void FSDL3PlatformBackend::SetContinuousResizeTick(const FDelegate<void()>& tick)
	{
		m_ContinuousResizeTick = tick;
	}

	void FSDL3PlatformBackend::WaitForEvents(u32 timeoutMs)
	{
		m_CanResizeTick = true;
		SDL_WaitEventTimeout(nullptr, (Sint32)timeoutMs);
		m_CanResizeTick = false;
	}

	void FSDL3PlatformBackend::PumpEvents()
	{
		m_CanResizeTick = true;

		// Handle SDL Events
		SDL_Event sdlEvent;

		while (SDL_PollEvent(&sdlEvent))
		{
			if (sdlEvent.type == SDL_EVENT_QUIT)
			{
				m_UserRequestedExit = true;

				for (const auto& [instanceHandle, instanceData] : m_Instances)
				{
					if (instanceData.eventSink != nullptr)
					{
						instanceData.eventSink->OnExitRequested();
					}
				}
				break;
			}

			if (sdlEvent.type >= SDL_EVENT_WINDOW_FIRST && sdlEvent.type <= SDL_EVENT_WINDOW_LAST)
			{
				ProcessWindowEvents(sdlEvent);
			}

			if (sdlEvent.type == SDL_EVENT_KEY_DOWN || sdlEvent.type == SDL_EVENT_KEY_UP ||
				sdlEvent.type == SDL_EVENT_MOUSE_MOTION || sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN || sdlEvent.type == SDL_EVENT_MOUSE_BUTTON_UP || sdlEvent.type == SDL_EVENT_MOUSE_WHEEL ||
				sdlEvent.type == SDL_EVENT_TEXT_INPUT)
			{
				ProcessInputEvents(sdlEvent);
			}
		}

		m_CanResizeTick = false;
	}

	void FSDL3PlatformBackend::SetInstanceEventSink(FInstanceHandle instance, IFPlatformEventSink* eventSink)
	{
		if (!m_Instances.Contains(instance))
		{
			return;
		}

		m_Instances[instance].eventSink = eventSink;
	}

	void FSDL3PlatformBackend::RegisterEventSink(IFPlatformEventSink* eventSink)
	{
		m_RegisteredSinks.Add(eventSink);
	}

	void FSDL3PlatformBackend::DeregisterEventSink(IFPlatformEventSink* eventSink)
	{
		m_RegisteredSinks.Remove(eventSink);
	}

	FVec2 FSDL3PlatformBackend::GetGlobalMousePosition()
	{
		return m_InputState.globalMousePosition;
	}

	bool FSDL3PlatformBackend::IsMouseOverWindow(FWindowHandle window)
	{
		if (!IsWayland())
		{
			// X11 reports a real global pointer, so coordinates stay meaningful
			// even when the pointer is outside the window.
			return true;
		}

		return !window.IsNull() && m_MouseOverWindow == window;
	}

	FVec2 FSDL3PlatformBackend::GetMousePosition(FWindowHandle window)
	{
		if (window.IsNull())
			return m_MousePosition;

		if (!IsWayland())
		{
			// The global pointer and GetWindowPosition() are both in OS window units:
			// physical pixels on Windows and X11, but already logical points on macOS.
			// So only divide by the part of the DPI scale the OS has not applied yet.
			f32 unitScale = GetDpiScaleForWindow(window);

			// Zero while minimized.
			const FVec2i pixelSize = GetWindowSizeInPixels(window);
			if (pixelSize.x > 0)
				unitScale *= (f32)GetWindowSize(window).x / (f32)pixelSize.x;

			return (m_InputState.globalMousePosition - GetWindowPosition(window).ToVec2()) / unitScale;
		}

		// Wayland has no global pointer. SDL tracks coordinates relative to the
		// window the pointer is over, in window (logical) pixels, which are the
		// same units as FSurface::GetAvailableSize().
		return m_MousePosition;
	}

	bool FSDL3PlatformBackend::IsWayland()
	{
		const char* driver = SDL_GetCurrentVideoDriver();
		return driver != nullptr && SDL_strcmp(driver, "wayland") == 0;
	}

	FVec2 FSDL3PlatformBackend::GetMouseWheelDelta()
	{
		return m_InputState.wheelDelta;
	}

	bool FSDL3PlatformBackend::IsKeyDown(EKeyCode key)
	{
		return m_InputState.keysDownThisTick.Contains(key);
	}

	bool FSDL3PlatformBackend::IsKeyUp(EKeyCode key)
	{
		return m_InputState.keysUpThisTick.Contains(key);
	}

	bool FSDL3PlatformBackend::IsKeyHeld(EKeyCode key)
	{
		if (!m_InputState.keyStates.Contains(key))
			return false;
		return m_InputState.keyStates[key];
	}

	bool FSDL3PlatformBackend::IsMouseButtonDown(EMouseButton mouseButton)
	{
		return m_InputState.mouseButtonsDownThisTick.Contains(mouseButton);
	}

	bool FSDL3PlatformBackend::IsMouseButtonUp(EMouseButton mouseButton)
	{
		return m_InputState.mouseButtonsUpThisTick.Contains(mouseButton);
	}

	bool FSDL3PlatformBackend::IsMouseButtonHeld(EMouseButton mouseButton)
	{
		if (!m_InputState.mouseButtonStates.Contains(mouseButton))
			return false;
		return m_InputState.mouseButtonStates[mouseButton] > 0;
	}

	int FSDL3PlatformBackend::GetMouseButtonClicks(EMouseButton mouseButton)
	{
		// It may have been released again already.
		if (m_InputState.mouseButtonsDownThisTick.Contains(mouseButton))
			return m_InputState.mouseButtonsDownThisTick[mouseButton];

		if (!m_InputState.mouseButtonStates.Contains(mouseButton))
			return 0;
		return m_InputState.mouseButtonStates[mouseButton];
	}

	bool FSDL3PlatformBackend::TestModifiers(EKeyModifier modifier)
	{
		return FEnumHasFlag(m_InputState.modifierStates, modifier);
	}

	EKeyModifier FSDL3PlatformBackend::GetModifierStates()
	{
		return m_InputState.modifierStates;
	}

	FSDL3PlatformWindow* FSDL3PlatformBackend::GetWindow(FWindowHandle windowHandle)
	{
		auto it = m_WindowsByHandle.Find(windowHandle);
		
		if (it != m_WindowsByHandle.end())
		{
			return it->second;
		}

		return nullptr;
	}

	FWindowHandle FSDL3PlatformBackend::CreateWindow([[maybe_unused]] FInstanceHandle instance, const FString& title, u32 width, u32 height, const FPlatformWindowInfo& info)
	{
		FSDL3PlatformWindow* parentWindow = nullptr;
		if (info.ParentWindow.IsValid())
		{
			parentWindow = GetWindow(info.ParentWindow);
		}

		FSDL3PlatformWindow* newWindow = new FSDL3PlatformWindow(title, width, height, info, parentWindow);
		
		if (newWindow->IsValid())
		{
			m_WindowsByHandle[newWindow->GetWindowHandle()] = newWindow;

			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowCreated(newWindow->GetWindowHandle());
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowCreated(newWindow->GetWindowHandle());
			}

			return newWindow->GetWindowHandle();
		}
		
		delete newWindow;

		return FWindowHandle::NullValue;
	}

	void FSDL3PlatformBackend::DestroyWindow(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return;
		}

		for (const auto& [instanceHandle, instanceData] : m_Instances)
		{
			if (instanceData.eventSink != nullptr)
			{
				instanceData.eventSink->OnWindowDestroyed(window);
			}
		}

		for (auto sink : m_RegisteredSinks)
		{
			sink->OnWindowDestroyed(window);
		}

		FSDL3PlatformWindow* platformWindow = m_WindowsByHandle[window];
		delete platformWindow;

		m_WindowsByHandle.Remove(window);
	}

    ETitleBarStyle FSDL3PlatformBackend::GetWindowTitleBarStyle(FWindowHandle window)
    {
	    auto it = m_WindowsByHandle.Find(window);
	    if (it == m_WindowsByHandle.End() || it->second == nullptr)
	        return ETitleBarStyle::Default;

	    return it->second->GetWindowTitleBarStyle();
    }

    FVec2i FSDL3PlatformBackend::GetWindowSizeInPixels(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return {};
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return {};
		}

		return sdlWindow->GetSizeInPixels();
	}

	bool FSDL3PlatformBackend::IsWindowTransparent(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
			return false;

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];

		return sdlWindow && (SDL_GetWindowFlags(sdlWindow->GetSdlHandle()) & SDL_WINDOW_TRANSPARENT);
	}

	FVec2i FSDL3PlatformBackend::GetWindowSize(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return {};
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return {};
		}

		return sdlWindow->GetSize();
	}

	FVec2i FSDL3PlatformBackend::GetWindowPosition(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return {};
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return {};
		}

		FVec2i parentPosition = {};

		if (FWindowHandle parentWindow = sdlWindow->GetParentWindowHandle(); parentWindow.IsValid())
		{
			parentPosition = GetWindowPosition(parentWindow);
		}

		return parentPosition + sdlWindow->GetPosition();
	}

	FRect FSDL3PlatformBackend::GetMonitorWorkArea(FVec2i desktopPosition)
	{
		// Wayland hides window positions, so callers cannot compute a real desktop position.
		if (IsWayland())
			return {};

		SDL_Point point{ desktopPosition.x, desktopPosition.y };
		SDL_DisplayID displayId = SDL_GetDisplayForPoint(&point);
		if (displayId == 0)
			return {};

		SDL_Rect rect{};
		if (!SDL_GetDisplayUsableBounds(displayId, &rect))
			return {};

		return FRect::FromSize((float)rect.x, (float)rect.y, (float)rect.w, (float)rect.h);
	}

	void FSDL3PlatformBackend::SetWindowPosition(FWindowHandle window, FVec2i position)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return;
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return;
		}

		FVec2i parentPosition = {};

		if (FWindowHandle parentWindow = sdlWindow->GetParentWindowHandle(); parentWindow.IsValid())
		{
			parentPosition = GetWindowPosition(parentWindow);
		}

		sdlWindow->SetPosition(position - parentPosition);
	}

	void FSDL3PlatformBackend::SetWindowMinimumSize(FWindowHandle window, FVec2i size)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return;
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return;
		}

		sdlWindow->SetMinimumSize(size);
	}

	void FSDL3PlatformBackend::SetWindowSize(FWindowHandle window, FVec2i size)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return;
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return;
		}

		sdlWindow->SetSize(size);
	}

	void FSDL3PlatformBackend::ShowWindow(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return;
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return;
		}

		sdlWindow->Show();
	}

	f32 FSDL3PlatformBackend::GetDpiScaleForWindow(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
		{
			return {};
		}

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (!sdlWindow)
		{
			return {};
		}

		return sdlWindow->GetDpiScale();
	}

	void FSDL3PlatformBackend::SetSystemCursor(ESystemCursor cursor)
	{
		auto it = m_SystemCursors.Find(cursor);
		if (it == m_SystemCursors.End() || it->second == nullptr)
			return;

		SDL_SetCursor(it->second);
	}

#if !FUSION_PLATFORM_MAC
	// SDL drops text typed into a popup unless text input is also on for the window that owns it.
	// Remove once fixed: https://github.com/libsdl-org/SDL/issues/17073
	static SDL_Window* GetPopupOwner(SDL_Window* window)
	{
		while (SDL_GetWindowFlags(window) & (SDL_WINDOW_POPUP_MENU | SDL_WINDOW_TOOLTIP))
			window = SDL_GetWindowParent(window);

		return window;
	}
#endif

	void FSDL3PlatformBackend::StartTextInput(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
			return;

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (sdlWindow)
		{
			SDL_StartTextInput(sdlWindow->GetSdlHandle());
#if !FUSION_PLATFORM_MAC
			SDL_StartTextInput(GetPopupOwner(sdlWindow->GetSdlHandle()));
#endif
		}
	}

	void FSDL3PlatformBackend::StopTextInput(FWindowHandle window)
	{
		if (!m_WindowsByHandle.Contains(window))
			return;

		FSDL3PlatformWindow* sdlWindow = m_WindowsByHandle[window];
		if (sdlWindow)
		{
			SDL_StopTextInput(sdlWindow->GetSdlHandle());
#if !FUSION_PLATFORM_MAC
			SDL_StopTextInput(GetPopupOwner(sdlWindow->GetSdlHandle()));
#endif
		}
	}

	TArray<EKeyCode> FSDL3PlatformBackend::GetKeysDownThisTick()
	{
		TArray<EKeyCode> result = m_InputState.keysDownThisTick;
		for (EKeyCode key : m_InputState.keyRepeatThisTick)
		{
			result.Add(key);
		}
		return result;
	}

	TArray<EKeyCode> FSDL3PlatformBackend::GetKeysUpThisTick()
	{
		return m_InputState.keysUpThisTick;
	}

	FString FSDL3PlatformBackend::GetTextInputThisTick()
	{
		return m_InputState.textInput;
	}

	void FSDL3PlatformBackend::ProcessWindowEvents(SDL_Event& event)
	{
		if (event.window.type == SDL_EVENT_WINDOW_RESIZED)
		{
			ProcessWindowResizeEvent(event.window.windowID);
		}
		else if (event.window.type == SDL_EVENT_WINDOW_MOVED)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowMoved(event.window.windowID, event.window.data1, event.window.data2);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowMoved(event.window.windowID, event.window.data1, event.window.data2);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) // Close a specific window
		{
			FSDL3PlatformWindow* window = m_WindowsByHandle[event.window.windowID];
			if (window)
			{
				for (const auto& [instanceHandle, instanceData] : m_Instances)
				{
					if (m_WindowsByHandle.Contains(event.window.windowID))
					{
						if (instanceData.eventSink != nullptr)
						{
							instanceData.eventSink->OnWindowCloseRequested(event.window.windowID);
						}
					}
				}

				for (auto sink : m_RegisteredSinks)
				{
					sink->OnWindowCloseRequested(event.window.windowID);
				}
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_MINIMIZED)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowMinimized(event.window.windowID);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowMinimized(event.window.windowID);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_SHOWN)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowShown(event.window.windowID);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowShown(event.window.windowID);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_EXPOSED)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowExposed(event.window.windowID);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowExposed(event.window.windowID);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_RESTORED)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowRestored(event.window.windowID);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowRestored(event.window.windowID);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_MAXIMIZED)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowMaximized(event.window.windowID);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowMaximized(event.window.windowID);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED)
		{
			FDisplayId displayId = (FDisplayId)event.window.data1;

			// Force a resize event so the renderer re-evaluates the swapchain for the new
			// display's DPI. SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED may not fire if both
			// displays report the same pixel size.
			ProcessWindowResizeEvent(event.window.windowID);

			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowDisplayChanged(event.window.windowID, displayId);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowDisplayChanged(event.window.windowID, displayId);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_FOCUS_GAINED)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowKeyboardFocusChanged(event.window.windowID, true);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowKeyboardFocusChanged(event.window.windowID, true);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_FOCUS_LOST)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowKeyboardFocusChanged(event.window.windowID, false);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowKeyboardFocusChanged(event.window.windowID, false);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_MOUSE_ENTER)
		{
			m_MouseOverWindow = FWindowHandle(event.window.windowID);

			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowMouseFocusChanged(event.window.windowID, true);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowMouseFocusChanged(event.window.windowID, true);
			}
		}
		else if (event.window.type == SDL_EVENT_WINDOW_MOUSE_LEAVE)
		{
			if (m_MouseOverWindow == FWindowHandle(event.window.windowID))
				m_MouseOverWindow = FWindowHandle::NullValue;

			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowMouseFocusChanged(event.window.windowID, false);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowMouseFocusChanged(event.window.windowID, false);
			}
		}
	}

	void FSDL3PlatformBackend::ProcessInputEvents(SDL_Event& event)
	{
		SDL_GetMouseState(&m_MousePosition.x, &m_MousePosition.y);
		u32 mouseBtnMask = SDL_GetGlobalMouseState(&m_GlobalMousePosition.x, &m_GlobalMousePosition.y);

		// TODO: Fix keyStatesDelayed: It is way too fast if FPS is high

		switch (event.type)
		{
		case SDL_EVENT_KEY_DOWN:
			m_InputWindowHandle = event.key.windowID;
			if (event.key.repeat)
			{
				m_KeyRepeatThisTick.Add((EKeyCode)event.key.key);
			}
			else if (m_KeyStates[(EKeyCode)event.key.key])
			{
				//keyStatesDelayed[(FKeyCode)event.key.key] = { .state = true, .lastEnabledTime = curTime };
			}
			else
			{
				m_KeysDownThisTick.Add((EKeyCode)event.key.key);
			}
			m_KeyStates[(EKeyCode)event.key.key] = true;
			m_ModifierStates = (EKeyModifier)event.key.mod;
			break;
		case SDL_EVENT_KEY_UP:
			m_InputWindowHandle = event.key.windowID;
			if (m_KeyStates[(EKeyCode)event.key.key])
			{
				m_KeysUpThisTick.Add((EKeyCode)event.key.key);
			}
			m_KeyStates[(EKeyCode)event.key.key] = false;
			//keyStatesDelayed[(FKeyCode)event.key.key] = { .state = false, .lastEnabledTime = 0 };
			m_ModifierStates = (EKeyModifier)event.key.mod;
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			m_InputWindowHandle = event.button.windowID;
			if (m_MouseButtonStates[(EMouseButton)event.button.button] != event.button.clicks)
			{
				m_MouseButtonsDownThisTick[(EMouseButton)event.button.button] = event.button.clicks;
			}
			m_MouseButtonStates[(EMouseButton)event.button.button] = event.button.clicks;
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			m_InputWindowHandle = event.button.windowID;
			if (m_MouseButtonStates[(EMouseButton)event.button.button] != 0)
			{
				m_MouseButtonsUpThisTick.Add((EMouseButton)event.button.button);
			}
			m_MouseButtonStates[(EMouseButton)event.button.button] = 0;
			break;
		case SDL_EVENT_MOUSE_MOTION:
			m_InputWindowHandle = event.motion.windowID;
			break;
		case SDL_EVENT_TEXT_INPUT:
			m_TextInput += event.text.text;
			break;
		case SDL_EVENT_MOUSE_WHEEL:
		{
			m_InputWindowHandle = event.wheel.windowID;
			// SDL's x is positive to the right, ours to the left. Ignore wheel.direction: the values
			// already follow the user's natural scrolling setting.
			m_WheelDelta += FVec2(-event.wheel.x, event.wheel.y);
		}
		break;
		}

		if (m_MouseButtonStates[EMouseButton::Left] != 0 && (mouseBtnMask & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) == 0)
		{
			m_MouseButtonsUpThisTick.Add(EMouseButton::Left);
			m_MouseButtonStates[EMouseButton::Left] = 0;
		}
	}

	void FSDL3PlatformBackend::ProcessWindowResizeEvent(FWindowHandle windowHandle)
	{
		if (windowHandle.IsNull())
			return;
		if (!m_WindowsByHandle.Contains(windowHandle))
			return;

		FSDL3PlatformWindow* window = m_WindowsByHandle[windowHandle];
		if (!window)
			return;

		int w = 0, h = 0;
		FVec2i size = window->GetSizeInPixels();
		w = size.x;
		h = size.y;

		if (w != 0 && h != 0)
		{
			for (const auto& [instanceHandle, instanceData] : m_Instances)
			{
				if (instanceData.eventSink != nullptr)
				{
					instanceData.eventSink->OnWindowResized(window->GetWindowHandle(), w, h);
				}
			}

			for (auto sink : m_RegisteredSinks)
			{
				sink->OnWindowResized(window->GetWindowHandle(), w, h);
			}
		}
	}

} // namespace Fusion
