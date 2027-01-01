#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    class FUSIONWIDGETS_API FNativeSurface : public FSurface
    {
        FUSION_CLASS(FNativeSurface, FSurface)
    protected:

        FNativeSurface(FString title, FVec2i size, const FPlatformWindowInfo& info = {});

        bool Initialize() override;

    public:

        // - Public API -

        //! @brief Returns null if the window could not be created.
        Ref<FNativeSurface> OpenChildWindow(const FString& title, FVec2i size, Ref<FWidget> content, const FPlatformWindowInfo& info = {});

        ETitleBarStyle GetNativeTitleBarStyle() const override;

        bool IsNativeSurface() const final { return true; }

        FWindowHandle GetWindowHandle() const override { return m_WindowHandle; }

        Ref<FSurface> GetFocusedSurface() const { return m_FocusedSurface.Lock(); }

        //! @brief Moves the window, in UI units relative to the parent surface. Call after AddChildSurface().
        //! The OS may place it elsewhere, for example to keep a popup on screen.
        void SetPositionInParent(FVec2 position) override;

        void SetSize(FVec2 size) override;

        void Show() override;

        //! @brief OS window units per UI unit. Positions and sizes given to the OS need this, and it is not
        //! always the DPI scale: macOS uses points.
        f32 GetWindowUnitScale() const;

        FVec2 WindowToSurfacePoint(FVec2 position) override;

        void RequestTextInput() override;
        void ReleaseTextInput() override;

        void OnWindowResized();

        void TickSurface() override;

    protected:

        FWindowHandle m_WindowHandle = FWindowHandle::NullValue;

        WeakRef<FSurface> m_FocusedSurface;

    private:

        //! @brief Keeps the user from making the window smaller than the MinWidth and MinHeight of its widget.
        void UpdateMinimumWindowSize();

        FVec2i m_MinimumWindowSize;

        FString m_InitialTitle;
        FVec2i m_InitialSize;
        FPlatformWindowInfo m_WindowInfo{};

        friend class FApplicationInstance;
    };
    
} // namespace Fusion
