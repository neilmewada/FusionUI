#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Fusion/Widgets.h"

#include <map>
#include <set>
#include <vector>

namespace Fusion::Tests
{
	//! @brief A platform with no real windows. Tests set the mouse and keys directly.
	class FFakePlatform : public IFPlatformBackend
	{
	public:

		// - Set by tests -

		FVec2 MousePosition;
		FVec2 WheelDelta;
		EKeyModifier Modifiers = EKeyModifier::None;

		void Press(EMouseButton button);
		void Release(EMouseButton button);
		void PressKey(EKeyCode key);
		void ReleaseKey(EKeyCode key);
		void TypeText(const FString& text) { m_Text = text; }

		//! @brief Gives a window the mouse and the keyboard. The application ignores both until then.
		void FocusWindow(FWindowHandle window);

		//! @brief Scale of the next window that opens.
		void SetNextWindowScale(f32 scale) { m_NextScale = scale; }

		//! @brief True as on Windows, where OS units are pixels. False as on macOS, where they are UI units.
		bool UsesPixels = false;
		FVec2i MinimumSizeOf(FWindowHandle window) const { return m_Windows.at(window.Get()).MinimumSize; }

		void ResizeWindow(FWindowHandle window, FVec2i size);

		//! @brief As if moved to another monitor. `size` is the new size in UI units.
		void ChangeWindowScale(FWindowHandle window, f32 scale, FVec2i size);

		//! @brief Forgets everything that only lasts one tick.
		void EndTick();

		// - IFPlatformBackend -

		FPlatformCapabilities GetCapabilities() override { return {}; }
		bool IsInitialized(FInstanceHandle) override { return m_Sink != nullptr; }
		FInstanceHandle InitializeInstance() override { return FInstanceHandle(0); }
		void Tick() override {}
		void ShutdownInstance(FInstanceHandle) override { m_Sink = nullptr; }
		bool IsUserRequestingExit() override { return false; }
		void* GetNativeWindowHandle(FWindowHandle) override { return nullptr; }
		void WaitForEvents(u32) override {}
		void PumpEvents() override {}
		void SetInstanceEventSink(FInstanceHandle, IFPlatformEventSink* sink) override { m_Sink = sink; }
		void RegisterEventSink(IFPlatformEventSink*) override {}
		void DeregisterEventSink(IFPlatformEventSink*) override {}

		FVec2 GetGlobalMousePosition() override { return MousePosition; }
		FVec2 GetMouseWheelDelta() override { return WheelDelta; }
		bool IsMouseButtonDown(EMouseButton button) override { return m_ButtonsDown.contains(button); }
		bool IsMouseButtonUp(EMouseButton button) override { return m_ButtonsUp.contains(button); }
		bool IsMouseButtonHeld(EMouseButton button) override { return m_ButtonsHeld.contains(button); }
		int  GetMouseButtonClicks(EMouseButton button) override { return IsMouseButtonDown(button) ? 1 : 0; }

		bool IsKeyDown(EKeyCode key) override { return m_KeysDown.Contains(key); }
		bool IsKeyUp(EKeyCode key) override { return m_KeysUp.Contains(key); }
		bool IsKeyHeld(EKeyCode key) override { return m_KeysHeld.contains(key); }
		TArray<EKeyCode> GetKeysDownThisTick() override { return m_KeysDown; }
		TArray<EKeyCode> GetKeysUpThisTick() override { return m_KeysUp; }
		FString GetTextInputThisTick() override { return m_Text; }
		bool TestModifiers(EKeyModifier modifier) override { return FEnumHasAllFlags(Modifiers, modifier); }
		EKeyModifier GetModifierStates() override { return Modifiers; }

		FWindowHandle CreateWindow(FInstanceHandle instance, const FString& title, u32 width, u32 height, const FPlatformWindowInfo& info) override;
		void DestroyWindow(FWindowHandle window) override;
		ETitleBarStyle GetWindowTitleBarStyle(FWindowHandle) override { return ETitleBarStyle::Default; }
		FVec2i GetWindowSizeInPixels(FWindowHandle window) override;
		FVec2i GetWindowSize(FWindowHandle window) override { return UsesPixels ? GetWindowSizeInPixels(window) : m_Windows.at(window.Get()).Size; }
		FVec2i GetWindowPosition(FWindowHandle) override { return {}; }
		FRect GetMonitorWorkArea(FVec2i) override { return {}; }
		void SetWindowPosition(FWindowHandle, FVec2i) override {}
		void SetWindowSize(FWindowHandle, FVec2i) override {}
		void SetWindowMinimumSize(FWindowHandle window, FVec2i size) override { m_Windows.at(window.Get()).MinimumSize = size; }
		void ShowWindow(FWindowHandle) override {}
		FVec2 GetMousePosition(FWindowHandle) override { return GetGlobalMousePosition(); }
		f32 GetDpiScaleForWindow(FWindowHandle window) override { return m_Windows.at(window.Get()).Scale; }
		void SetSystemCursor(ESystemCursor) override {}

	private:

		struct FWindow
		{
			FVec2i Size;
			f32 Scale = 1.0f;
			FVec2i MinimumSize;
		};

		IFPlatformEventSink* m_Sink = nullptr;
		std::map<u32, FWindow> m_Windows;
		u32 m_NextWindow = 0;
		f32 m_NextScale = 1.0f;

		std::set<EMouseButton> m_ButtonsDown, m_ButtonsUp, m_ButtonsHeld;
		TArray<EKeyCode> m_KeysDown, m_KeysUp;
		std::set<EKeyCode> m_KeysHeld;
		FString m_Text;
	};
}
