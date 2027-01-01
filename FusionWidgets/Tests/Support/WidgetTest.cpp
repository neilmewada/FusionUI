#include "WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <atomic>
#include <cstdio>

namespace Fusion::Tests
{
	static std::atomic<int> s_ErrorCount = 0;
	static std::atomic<int> s_WarningCount = 0;

	static void CountErrors(FLogLevel level, const char* category, const char* message)
	{
		if (level >= FLogLevel::Error)
			s_ErrorCount++;
		else if (level == FLogLevel::Warning)
			s_WarningCount++;

		if (level >= FLogLevel::Warning)
			std::fprintf(stderr, "[Fusion][%s] %s\n", category, message);
	}

	FTestApp::FTestApp()
	{
		SetLogSink(CountErrors);

		App = NewObject<FApplicationInstance>(nullptr, FName("TestApp"));
		App->Initialize({ .PlatformBackend = &Platform, .RenderBackend = &Renderer });
	}

	FTestApp::~FTestApp()
	{
		App->Shutdown();
		App = nullptr;
	}

	Ref<FNativeSurface> FTestApp::Open(Ref<FWidget> content, FVec2i size, f32 scale)
	{
		Platform.SetNextWindowScale(scale);
		Ref<FNativeSurface> surface = App->OpenWindow("Test", size, content);
		Window = surface->GetWindowHandle();
		Platform.FocusWindow(Window);
		return surface;
	}

	void FTestApp::Tick(int count)
	{
		for (int i = 0; i < count; i++)
		{
			App->Tick();
			Platform.EndTick();
		}
	}

	int FTestApp::ErrorCount() { return s_ErrorCount; }

	int FTestApp::WarningCount() { return s_WarningCount; }

	void FTestApp::ResetErrors() { s_ErrorCount = s_WarningCount = 0; }

	void FWidgetTest::SetUp()
	{
		FTestApp::ResetErrors();
		m_App = std::make_unique<FTestApp>();
	}

	void FWidgetTest::TearDown()
	{
		m_Surface = nullptr;
		m_App = nullptr;

		if (!m_ErrorsExpected)
			EXPECT_EQ(FTestApp::ErrorCount(), 0) << "FusionUI logged errors, see above";
	}

	void FWidgetTest::Show(Ref<FWidget> widget, FVec2i size, f32 scale)
	{
		m_Surface = m_App->Open(widget, size, scale);
		Tick();
	}

	int FWidgetTest::FramesIn(int ticks)
	{
		const int before = m_App->Renderer.FrameCount;
		Tick(ticks);
		return m_App->Renderer.FrameCount - before;
	}

	void FWidgetTest::MoveMouse(FVec2 position)
	{
		m_App->Platform.MousePosition = position;
		Tick();
	}

	void FWidgetTest::HoldMouse()
	{
		m_App->Platform.Press(EMouseButton::Left);
		Tick();
	}

	void FWidgetTest::ReleaseMouse()
	{
		m_App->Platform.Release(EMouseButton::Left);
		Tick();
	}

	void FWidgetTest::Click(FVec2 position)
	{
		MoveMouse(position);
		HoldMouse();
		ReleaseMouse();
	}

	void FWidgetTest::RightClick(FVec2 position)
	{
		MoveMouse(position);
		m_App->Platform.Press(EMouseButton::Right);
		Tick();
		m_App->Platform.Release(EMouseButton::Right);
		Tick();
	}

	void FWidgetTest::Scroll(FVec2 delta)
	{
		m_App->Platform.WheelDelta = delta;
		Tick();
	}

	void FWidgetTest::PressKey(EKeyCode key, EKeyModifier modifiers)
	{
		m_App->Platform.Modifiers = modifiers;
		m_App->Platform.PressKey(key);
		Tick();
		m_App->Platform.ReleaseKey(key);
		Tick();
		m_App->Platform.Modifiers = EKeyModifier::None;
	}

	void FWidgetTest::TypeText(const FString& text)
	{
		m_App->Platform.TypeText(text);
		Tick();
	}

	FColor FWidgetTest::ColorAt(FVec2 position) const
	{
		std::string whyNot;
		const std::optional<FColor> color = FFrameReader(LastFrame()).ColorAt(position, whyNot);
		if (!color)
			ADD_FAILURE() << "No single colour at (" << position.x << ", " << position.y << "): " << whyNot;
		return color.value_or(FColor());
	}

	FVec2 FWidgetTest::CenterOf(FWidget& widget) const
	{
		return widget.GetGlobalTransform().TransformPoint(widget.GetLayoutSize() * 0.5f);
	}
}
