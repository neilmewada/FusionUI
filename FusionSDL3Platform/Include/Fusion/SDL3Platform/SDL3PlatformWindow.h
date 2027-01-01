#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

	class FUSIONSDL3PLATFORM_API FSDL3PlatformWindow
    {
    public:

        FSDL3PlatformWindow(const FString& title, u32 width, u32 height, const FPlatformWindowInfo& info, FSDL3PlatformWindow* parentWindow = nullptr);

		~FSDL3PlatformWindow();

		bool IsValid() const { return m_WindowHandle.IsValid(); }

		FWindowHandle GetWindowHandle() const { return m_WindowHandle; }

		FWindowHandle GetParentWindowHandle() const { return m_ParentWindowHandle; }

		FVec2i GetSizeInPixels();
		FVec2i GetSize();

		FVec2i GetPosition();
		void SetPosition(FVec2i position);
		void SetSize(FVec2i size);

		void SetMinimumSize(FVec2i size);
		void Show();

		f32 GetDpiScale();

		EPlatformWindowFlags GetInitialFlags() const { return m_InitialFlags; }

		SDL_Window* GetSdlHandle() const { return m_SdlWindow; }

	    ETitleBarStyle GetWindowTitleBarStyle() const { return m_TitleBarStyle; }

    private:

		FWindowHandle m_WindowHandle = FWindowHandle::NullValue;
		FWindowHandle m_ParentWindowHandle = FWindowHandle::NullValue;
		SDL_Window* m_SdlWindow = nullptr;

		EPlatformWindowFlags m_InitialFlags = EPlatformWindowFlags::None;
	    ETitleBarStyle m_TitleBarStyle = ETitleBarStyle::Default;
    };

} // namespace Fusion
