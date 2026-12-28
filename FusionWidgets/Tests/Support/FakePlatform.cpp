#include "FakePlatform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	void FFakePlatform::Press(EMouseButton button)
	{
		m_ButtonsDown.insert(button);
		m_ButtonsHeld.insert(button);
	}

	void FFakePlatform::Release(EMouseButton button)
	{
		m_ButtonsUp.insert(button);
		m_ButtonsHeld.erase(button);
	}

	void FFakePlatform::PressKey(EKeyCode key)
	{
		m_KeysDown.Add(key);
		m_KeysHeld.insert(key);
	}

	void FFakePlatform::ReleaseKey(EKeyCode key)
	{
		m_KeysUp.Add(key);
		m_KeysHeld.erase(key);
	}

	void FFakePlatform::FocusWindow(FWindowHandle window)
	{
		m_Sink->OnWindowMouseFocusChanged(window, true);
		m_Sink->OnWindowKeyboardFocusChanged(window, true);
	}

	void FFakePlatform::ResizeWindow(FWindowHandle window, FVec2i size)
	{
		m_Windows.at(window.Get()).Size = size;
		m_Sink->OnWindowResized(window, (u32)size.x, (u32)size.y);
	}

	void FFakePlatform::ChangeWindowScale(FWindowHandle window, f32 scale, FVec2i size)
	{
		m_Windows.at(window.Get()).Scale = scale;
		ResizeWindow(window, size);
	}

	void FFakePlatform::EndTick()
	{
		m_ButtonsDown.clear();
		m_ButtonsUp.clear();
		m_KeysDown.Clear();
		m_KeysUp.Clear();
		m_Text = {};
		WheelDelta = {};
	}

	FWindowHandle FFakePlatform::CreateWindow(FInstanceHandle, const FString&, u32 width, u32 height, const FPlatformWindowInfo&)
	{
		m_Windows[m_NextWindow] = { FVec2i((int)width, (int)height), m_NextScale };
		return FWindowHandle(m_NextWindow++);
	}

	void FFakePlatform::DestroyWindow(FWindowHandle window)
	{
		// The application still asks about the window while it cleans up.
		m_Sink->OnWindowDestroyed(window);
		m_Windows.erase(window.Get());
	}

	FVec2i FFakePlatform::GetWindowSizeInPixels(FWindowHandle window)
	{
		const FWindow& info = m_Windows.at(window.Get());
		return FVec2i((int)(info.Size.x * info.Scale), (int)(info.Size.y * info.Scale));
	}
}
