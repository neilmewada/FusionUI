#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "FakePlatform.h"
#include "FakeRenderer.h"
#include "FrameReader.h"

#include <memory>

namespace Fusion::Tests
{
	//! @brief A real application on fake backends. Shuts down when destroyed.
	struct FTestApp
	{
		FFakePlatform Platform;
		FFakeRenderer Renderer{ &Platform };
		Ref<FApplicationInstance> App;
		FWindowHandle Window;	// the last one opened

		FTestApp();
		~FTestApp();
		FTestApp(const FTestApp&) = delete;
		FTestApp& operator=(const FTestApp&) = delete;

		//! @brief Opens a window and gives it the mouse and keyboard.
		Ref<FNativeSurface> Open(Ref<FWidget> content, FVec2i size = { 800, 600 }, f32 scale = 1.0f);
		void Tick(int count = 1);

		//! @brief Errors FusionUI logged since the last reset. A widget that throws is hidden, so this is the only sign of it.
		static int  ErrorCount();
		static int  WarningCount();
		static void ResetErrors();
	};

	class FWidgetTest : public ::testing::Test
	{
	protected:

		void SetUp() override;
		void TearDown() override;

		void Show(Ref<FWidget> widget, FVec2i size = { 800, 600 }, f32 scale = 1.0f);
		void Tick(int count = 1) { m_App->Tick(count); }

		void MoveMouse(FVec2 position);
		void HoldMouse();
		void ReleaseMouse();
		void Click(FVec2 position);
		void RightClick(FVec2 position);
		void Scroll(FVec2 delta);
		void PressKey(EKeyCode key, EKeyModifier modifiers = EKeyModifier::None);
		void TypeText(const FString& text);
		void ResizeWindow(FVec2i size) { m_App->Platform.ResizeWindow(m_App->Window, size); }

		void ChangeScale(f32 scale, FVec2i size) { m_App->Platform.ChangeWindowScale(m_App->Window, scale, size); }

		FVec2 CenterOf(FWidget& widget) const;
		FWidget* WidgetAt(FVec2 position) const { return m_Surface->HitTestWidget(position); }
		Ref<FNativeSurface> GetSurface() const { return m_Surface; }
		FFakePlatform& GetPlatform() const { return m_App->Platform; }
		FVec2i MinimumWindowSize() const { return m_App->Platform.MinimumSizeOf(m_App->Window); }
		IPtr<FRenderSnapshot> LastFrame() const { return m_App->Renderer.LastFrame(m_App->Window); }

		//! @brief How many frames the next ticks send to the renderer.
		int FramesIn(int ticks);

		//! @brief Fails the test if the colour can't be worked out, such as on text.
		FColor ColorAt(FVec2 position) const;

		//! @brief Lets this test pass even if FusionUI logs errors.
		void ExpectErrors() { m_ErrorsExpected = true; }

	private:

		std::unique_ptr<FTestApp> m_App;
		Ref<FNativeSurface> m_Surface;
		bool m_ErrorsExpected = false;
	};
}
