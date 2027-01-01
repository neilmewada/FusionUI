#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	
	FNativeSurface::FNativeSurface(FString title, FVec2i size, const FPlatformWindowInfo& info)
		: m_InitialTitle(MoveTemp(title)), m_InitialSize(size), m_WindowInfo(info)
	{

	}

	bool FNativeSurface::Initialize()
	{
		Ref<FApplicationInstance> application = GetApplication();
		FUSION_ASSERT(application.IsValid(), "Application Instance not found!");

		// An overlay parent returns the window it is drawn in.
		if (Ref<FSurface> parent = GetParentSurface())
			m_WindowInfo.ParentWindow = parent->GetWindowHandle();

		// Before Super::Initialize(), so a failure leaves nothing to clean up.
		m_WindowHandle = application->GetPlatformBackend()->CreateWindow(application->GetInstanceHandle(), m_InitialTitle, m_InitialSize.width, m_InitialSize.height, m_WindowInfo);
		if (m_WindowHandle.IsNull())
		{
			FUSION_LOG_ERROR("Surface", "Failed to create the window for surface [{}].", GetName());
			return false;
		}

		if (!Super::Initialize())
		{
			application->GetPlatformBackend()->DestroyWindow(m_WindowHandle);
			m_WindowHandle = FWindowHandle::NullValue;
			return false;
		}

		application->RegisterNativeSurface(this);

		m_RenderTarget = application->AcquireWindowRenderTarget(m_WindowHandle);

		m_DpiScale = application->GetDpiScaleForWindow(m_WindowHandle);

		FVec2i pixelSize = application->GetWindowSizeInPixels(m_WindowHandle);

		m_AvailableSize = FVec2((float)pixelSize.x, (float)pixelSize.y) / m_DpiScale;
		m_PixelSize = pixelSize.ToVec2();

		return true;
	}

	Ref<FNativeSurface> FNativeSurface::OpenChildWindow(const FString& title, FVec2i size, Ref<FWidget> content, const FPlatformWindowInfo& info)
	{
		if (!GetApplication())
			return nullptr;

		Ref<FNativeSurface> nativeSurface = NewObject<FNativeSurface>(this, title, size, info);

		if (!AddChildSurface(nativeSurface))
			return nullptr;

		nativeSurface->SetOwningWidget(content);

		return nativeSurface;
	}

	ETitleBarStyle FNativeSurface::GetNativeTitleBarStyle() const
    {
	    if (Ref<FApplicationInstance> application = GetApplication())
	    {
	        return application->GetWindowTitleBarStyle(m_WindowHandle);
	    }
        return FSurface::GetNativeTitleBarStyle();
    }

	void FNativeSurface::SetPositionInParent(FVec2 position)
	{
		Ref<FApplicationInstance> application = GetApplication();
		Ref<FSurface> parent = GetParentSurface();

		if (!application || !parent || m_WindowHandle.IsNull())
		{
			FUSION_LOG_ERROR("Surface", "SetPositionInParent() ignored on surface [{}]: add it to a parent surface first.", GetName());
			return;
		}

		IFPlatformBackend* platform = application->GetPlatformBackend();
		const FWindowHandle parentWindow = parent->GetWindowHandle();

		// The OS counts from the parent window, so add the offsets of any overlays in between.
		const FVec2 positionInWindow = position - parent->WindowToSurfacePoint(FVec2());

		const f32 scale = parent->GetNativeSurface()->GetWindowUnitScale();

		const FVec2i offset(FMath::RoundToInt(positionInWindow.x * scale), FMath::RoundToInt(positionInWindow.y * scale));

		platform->SetWindowPosition(m_WindowHandle, platform->GetWindowPosition(parentWindow) + offset);
	}

	void FNativeSurface::SetSize(FVec2 size)
	{
		Ref<FApplicationInstance> application = GetApplication();
		if (!application || m_WindowHandle.IsNull())
			return;

		auto platform = application->GetPlatformBackend();
		FVec2 windowSize = GetWindowUnitScale() * size;

		platform->SetWindowSize(m_WindowHandle, FVec2i(FMath::CeilToInt(windowSize.x), FMath::CeilToInt(windowSize.y)));
	}

	void FNativeSurface::Show()
	{
		Ref<FApplicationInstance> application = GetApplication();
		if (!application || m_WindowHandle.IsNull())
			return;

		application->GetPlatformBackend()->ShowWindow(m_WindowHandle);
	}

	f32 FNativeSurface::GetWindowUnitScale() const
	{
		Ref<FApplicationInstance> application = GetApplication();
		if (!application)
			return 1.0f;

		IFPlatformBackend* platform = application->GetPlatformBackend();
		const f32 dpiScale = platform->GetDpiScaleForWindow(m_WindowHandle);

		// Zero while minimized.
		const FVec2i pixelSize = platform->GetWindowSizeInPixels(m_WindowHandle);
		if (pixelSize.x <= 0)
			return dpiScale;

		return dpiScale * (f32)platform->GetWindowSize(m_WindowHandle).x / (f32)pixelSize.x;
	}

    FVec2 FNativeSurface::WindowToSurfacePoint(FVec2 position)
	{
		// `position` is already relative to this window, in logical window pixels:
		// the platform backend reports SDL_GetMouseState() coordinates, and
		// m_AvailableSize is the window size in the same units
		// (pixel size / dpi scale). Nothing to convert.
		return position;
	}

    void FNativeSurface::RequestTextInput()
	{
		if (Ref<FApplicationInstance> app = GetApplication())
			app->GetPlatformBackend()->StartTextInput(m_WindowHandle);
	}

	void FNativeSurface::ReleaseTextInput()
	{
		if (Ref<FApplicationInstance> app = GetApplication())
			app->GetPlatformBackend()->StopTextInput(m_WindowHandle);
	}

	void FNativeSurface::TickSurface()
	{
		// Before the layout, because the window may grow.
		UpdateMinimumWindowSize();

		Super::TickSurface();
	}

	void FNativeSurface::UpdateMinimumWindowSize()
	{
		// Popups are sized to fit their content, and the user can't resize them.
		const bool isPopup = FEnumHasFlag(m_WindowInfo.WindowFlags, EPlatformWindowFlags::PopupMenu) ||
			FEnumHasFlag(m_WindowInfo.WindowFlags, EPlatformWindowFlags::ToolTip);

		Ref<FApplicationInstance> application = GetApplication();
		if (isPopup || !application || m_WindowHandle.IsNull() || !GetRootWidget())
			return;

		// Checked each time instead of on changes, because it also depends on the style and the scale.
		FVec2 size;
		if (Ref<FWidget> widget = GetRootWidget()->GetChild(); widget && !widget->IsExcluded())
		{
			const FMargin margin = widget->Margin();
			size = widget->GetMinimumContentSize() + FVec2(margin.left + margin.right, margin.top + margin.bottom);
		}

		size = size * GetWindowUnitScale();

		const FVec2i minimumSize(FMath::CeilToInt(size.x), FMath::CeilToInt(size.y));
		if (minimumSize == m_MinimumWindowSize)
			return;

		m_MinimumWindowSize = minimumSize;
		application->GetPlatformBackend()->SetWindowMinimumSize(m_WindowHandle, minimumSize);
	}

	void FNativeSurface::OnWindowResized()
	{
		if (Ref<FApplicationInstance> application = GetApplication())
		{
			SetDpiScale(application->GetDpiScaleForWindow(m_WindowHandle));

			FVec2i pixelSize = application->GetWindowSizeInPixels(m_WindowHandle);

			// Outside the check below: a new scale can change this and leave the available size the same.
			m_PixelSize = pixelSize.ToVec2();
			MarkCompositeNeeded();

			FVec2 availableSize = FVec2((f32)pixelSize.x, (f32)pixelSize.y) / m_DpiScale;

			if (m_AvailableSize != availableSize)
			{
				m_AvailableSize = availableSize;

				OnSurfaceResize();
			}
		}
	}

} // namespace Fusion
