#include "Fusion/SDL3Platform.h"
#include "PAL/SDL3Platform.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    SDL_HitTestResult SDLHitTest([[maybe_unused]] SDL_Window *win, const SDL_Point *area, void *)
    {
        if (area->y < 28) {
            if (area->x < 80) {
                return SDL_HITTEST_NORMAL; // Pass to Native Traffic Lights
            }

            // ONLY return DRAGGABLE for the specific gaps between your widgets.
            return SDL_HITTEST_DRAGGABLE;
        }
        return SDL_HITTEST_NORMAL;
    }

	FSDL3PlatformWindow::FSDL3PlatformWindow(const FString& title, u32 width, u32 height, const FPlatformWindowInfo& info, FSDL3PlatformWindow* parentWindow)
	{
		u32 flags = SDL_WINDOW_HIGH_PIXEL_DENSITY;
		if (info.Resizable)
			flags |= SDL_WINDOW_RESIZABLE;
		if (info.Hidden)
			flags |= SDL_WINDOW_HIDDEN;

        m_TitleBarStyle = info.TitleBarStyle;
#if !FUSION_PLATFORM_MAC
        if (m_TitleBarStyle != ETitleBarStyle::Default) // Transparent title bars only supported on Mac
            m_TitleBarStyle = ETitleBarStyle::NoTitleBar;
#endif

		if (m_TitleBarStyle != ETitleBarStyle::Default)
			flags |= SDL_WINDOW_BORDERLESS;

#if FUSION_TRAIT_METAL_SUPPORTED
		flags |= SDL_WINDOW_METAL;
#elif FUSION_TRAIT_VULKAN_SUPPORTED
		flags |= SDL_WINDOW_VULKAN;
#endif

		if (info.Maximised)
			flags |= SDL_WINDOW_MAXIMIZED;
		if (info.Fullscreen)
			flags |= SDL_WINDOW_FULLSCREEN;
		if (FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::PopupMenu))
			flags |= SDL_WINDOW_POPUP_MENU;
		if (FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::ToolTip))
			flags |= SDL_WINDOW_TOOLTIP;
		if (FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::Utility))
			flags |= SDL_WINDOW_UTILITY;
		if (FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::NotFocusable))
			flags |= SDL_WINDOW_NOT_FOCUSABLE;
		if (FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::Transparent))
			flags |= SDL_WINDOW_TRANSPARENT;

		const bool isPopup = FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::ToolTip) ||
			FEnumHasFlag(info.WindowFlags, EPlatformWindowFlags::PopupMenu);

		int x = SDL_WINDOWPOS_CENTERED;
		int y = SDL_WINDOWPOS_CENTERED;

		// Popup positions are relative to the parent window, so centering on the screen does not apply.
		if (isPopup || !info.OpenCentered)
		{
			x = info.OpenPos.x;
			y = info.OpenPos.y;
		}

		if (isPopup)
		{
			if (parentWindow == nullptr)
			{
				FUSION_LOG_ERROR("SDL3PlatformWindow", "Failed to create SDL popup window: Parent window not specified");
				return;
			}

			m_ParentWindowHandle = parentWindow->GetWindowHandle();

			m_SdlWindow = SDL_CreatePopupWindow(parentWindow->GetSdlHandle(), x, y, width, height, flags);
		}
		else
		{
			m_SdlWindow = SDL_CreateWindow(title.CStr(), width, height, flags);
		}

		if (m_SdlWindow == nullptr)
		{
			FUSION_LOG_ERROR("SDL3PlatformWindow", "Failed to create SDL window: {}", SDL_GetError());
			return;
		}

		m_InitialFlags = info.WindowFlags;
		
		if (!isPopup)
	    {
			FSDL3Platform::SetupWindow(m_SdlWindow, info);

		    SDL_SetWindowPosition(m_SdlWindow, x, y);
			SetMinimumSize(FVec2i());

			if (parentWindow != nullptr)
			{
				// SDL does not allow a popup to own a normal window, so use the window the popup belongs to.
				SDL_Window* owner = parentWindow->GetSdlHandle();
				while (owner != nullptr && (SDL_GetWindowFlags(owner) & (SDL_WINDOW_POPUP_MENU | SDL_WINDOW_TOOLTIP)))
					owner = SDL_GetWindowParent(owner);

				// m_ParentWindowHandle stays null: it is for popups, whose position is relative to the parent.
				if (!SDL_SetWindowParent(m_SdlWindow, owner))
					FUSION_LOG_ERROR("SDL3PlatformWindow", "Failed to set the parent of an SDL window: {}", SDL_GetError());
			}
	    }

        if (m_TitleBarStyle != ETitleBarStyle::Default)
		{
		    SDL_SetWindowHitTest(m_SdlWindow, SDLHitTest, this);
		}
		
		m_WindowHandle = SDL_GetWindowID(m_SdlWindow);
	}

	FSDL3PlatformWindow::~FSDL3PlatformWindow()
	{
		if (m_SdlWindow)
		{
			SDL_DestroyWindow(m_SdlWindow);
			m_SdlWindow = nullptr;
		}
	}

	FVec2i FSDL3PlatformWindow::GetSizeInPixels()
	{
		int w = 0, h = 0;
		SDL_GetWindowSizeInPixels(m_SdlWindow, &w, &h);
		return FVec2i(w, h);
	}

	FVec2i FSDL3PlatformWindow::GetSize()
	{
		int w = 0, h = 0;
		SDL_GetWindowSize(m_SdlWindow, &w, &h);
		return FVec2i(w, h);
	}

	FVec2i FSDL3PlatformWindow::GetPosition()
	{
		int x = 0, y = 0;
		SDL_GetWindowPosition(m_SdlWindow, &x, &y);
		return FVec2i(x, y);
	}

	void FSDL3PlatformWindow::SetPosition(FVec2i position)
	{
		SDL_SetWindowPosition(m_SdlWindow, position.x, position.y);
	}

	void FSDL3PlatformWindow::SetSize(FVec2i size)
	{
		SDL_SetWindowSize(m_SdlWindow, size.width, size.height);
	}

	void FSDL3PlatformWindow::SetMinimumSize(FVec2i size)
	{
		// Below this, a window is too small to grab and make larger again.
		constexpr int smallest = 32;

		SDL_SetWindowMinimumSize(m_SdlWindow, FMath::Max(size.width, smallest), FMath::Max(size.height, smallest));
	}

	void FSDL3PlatformWindow::Show()
	{
		SDL_ShowWindow(m_SdlWindow);
	}

	f32 FSDL3PlatformWindow::GetDpiScale()
	{
		return FSDL3Platform::GetWindowDpiScale(m_SdlWindow);
	}
} // namespace Fusion

