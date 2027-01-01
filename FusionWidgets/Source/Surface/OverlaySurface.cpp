#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    FOverlaySurface::FOverlaySurface(FName name) : Super(MoveTemp(name))
    {
	    
    }

    bool FOverlaySurface::Initialize()
    {
        if (!Super::Initialize())
            return false;

        if (Ref<FSurface> parent = GetParentSurface())
        {
            m_DpiScale = parent->GetDpiScale();
            m_PixelSize = m_AvailableSize * m_DpiScale;
        }

        return true;
    }

    void FOverlaySurface::SetDpiScale(f32 scale)
    {
        Super::SetDpiScale(scale);

        m_PixelSize = m_AvailableSize * m_DpiScale;
    }

    FVec2 FOverlaySurface::GetPositionInParent()
    {
        return m_PositionInParent;
    }

    void FOverlaySurface::SetPositionInParent(FVec2 position)
    {
        if (m_PositionInParent == position)
            return;

        m_PositionInParent = position;

        MarkCompositeNeeded();
    }

    void FOverlaySurface::SetSize(FVec2 size)
    {
        if (m_AvailableSize == size)
            return;

        m_AvailableSize = size;
        m_PixelSize = m_AvailableSize * m_DpiScale;

        OnSurfaceResize();
    }

    FWindowHandle FOverlaySurface::GetWindowHandle() const
    {
        if (Ref<FSurface> parent = GetParentSurface())
        {
            return parent->GetWindowHandle();
        }

	    return Super::GetWindowHandle();
    }

    FVec2 FOverlaySurface::WindowToSurfacePoint(FVec2 position)
    {
        if (Ref<FSurface> parent = GetParentSurface())
        {
            return parent->WindowToSurfacePoint(position) - m_PositionInParent;
        }

        return position;
    }

    void FOverlaySurface::RequestTextInput()
    {
        if (Ref<FApplicationInstance> app = GetApplication())
        {
            if (auto windowHandle = GetWindowHandle(); windowHandle.IsValid())
	        {
		        app->GetPlatformBackend()->StartTextInput(windowHandle);
	        }
        }
    }

    void FOverlaySurface::ReleaseTextInput()
    {
        if (Ref<FApplicationInstance> app = GetApplication())
        {
            if (auto windowHandle = GetWindowHandle(); windowHandle.IsValid())
            {
                app->GetPlatformBackend()->StopTextInput(windowHandle);
            }
        }
    }

}
