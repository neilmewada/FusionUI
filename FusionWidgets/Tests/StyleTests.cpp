#include "Support/WidgetTest.h"

#include <chrono>
#include <thread>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	TEST_F(FWidgetTest, ExtendsCopiesTheFont)
	{
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FLabel, "Base", Font)
			{
				Font = FFont::Bold("Roboto", 30);
			}
			FUSION_STYLE(FLabel, "Derived", Color)
			{
				Extends("Base");
				Color = FColors::White;
			}
		});

		FFont font;
		ASSERT_TRUE(theme->FindStyle("Derived")->TryGet("Font", font, EStyleState::Default));
		EXPECT_EQ(font, FFont::Bold("Roboto", 30));
	}

	TEST_F(FWidgetTest, ExtendingAMissingStyleWarns)
	{
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FLabel, "Derived", Color)
			{
				Extends("Missing");
				Color = FColors::White;
			}
		});

		EXPECT_EQ(FTestApp::WarningCount(), 1);
	}

	//! @brief Warnings logged by two widgets that both use this style name. Empty means no style name.
	static int WarningsFromTwoLabels(const char* styleName)
	{
		FTestApp app;
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->Style("Known");
		app.App->SetRootTheme(theme);

		Ref<FLabel> first = NewObject<FLabel>(nullptr);
		Ref<FLabel> second = NewObject<FLabel>(nullptr);
		if (*styleName)
		{
			first->Style(styleName);
			second->Style(styleName);
		}

		Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
		(*stack)(*first, *second);

		FTestApp::ResetErrors();
		app.Open(stack);
		app.Tick();
		return FTestApp::WarningCount();
	}

	TEST_F(FWidgetTest, MissingStyleWarnsOncePerName)
	{
		EXPECT_EQ(WarningsFromTwoLabels("Mising"), 1);
	}

	TEST_F(FWidgetTest, KnownOrUnnamedStyleDoesNotWarn)
	{
		EXPECT_EQ(WarningsFromTwoLabels("Known"), 0);
		EXPECT_EQ(WarningsFromTwoLabels(""), 0);
	}

	TEST_F(FWidgetTest, DisabledWinsOverOtherStates)
	{
		using enum EStyleState;

		FStyleValue<f32> value;
		value.Add(1, Default);
		value.Add(2, Disabled);
		value.Add(3, Hovered);
		value.Add(4, Pressed | Hovered);
		EXPECT_EQ(value.Resolve(Disabled | Hovered), 2);
		EXPECT_EQ(value.Resolve(Disabled | Hovered | Pressed), 2);

		// Among overrides for Disabled, the more specific one still wins.
		value.Add(5, Disabled | Checked);
		EXPECT_EQ(value.Resolve(Disabled | Checked | Hovered), 5);

		// Nothing changes for an enabled widget.
		EXPECT_EQ(value.Resolve(Hovered), 3);
		EXPECT_EQ(value.Resolve(Hovered | Pressed), 4);
		EXPECT_EQ(value.Resolve(Checked), 1);
	}

	TEST_F(FWidgetTest, ButtonDisabledUnderTheMouseLooksDisabled)
	{
		FTestApp app;
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FButton, "Base", Background)
			{
				FUSION_ON(Disabled) { Background = FColors::Red; }
			}
			FUSION_STYLE(FButton, "Primary", Background)
			{
				Extends("Base");
				Background = FColors::White;
				FUSION_ON(Hovered) { Background = FColors::Green; }
			}
		});
		app.App->SetRootTheme(theme);

		Ref<FButton> button = NewObject<FButton>(nullptr);
		button->Style("Primary");
		app.Open(button);
		app.Platform.MousePosition = FVec2(400, 300);
		app.Tick(2);
		ASSERT_EQ(button->Background(), FBrush(FColors::Green));

		button->Enabled(false);
		EXPECT_EQ(button->Background(), FBrush(FColors::Red));
	}

	//! @brief A button that is black, and red while hovered.
	class TransitionTest : public FWidgetTest
	{
	protected:

		FTestApp App;
		Ref<FButton> Button;

		void Open(FStyleSheet styles)
		{
			Ref<FTheme> theme = NewObject<FTheme>(nullptr);
			theme->MergeStyleSheet(std::move(styles));
			App.App->SetRootTheme(theme);

			Button = NewObject<FButton>(nullptr);
			Button->Style("Animated");
			App.Platform.MousePosition = FVec2(-10, -10);
			App.Open(Button);

			// The first style is applied through the same transition, so let it finish.
			Wait(400);
			ASSERT_NEAR(Redness(), 0, 0.01f);
		}

		void Wait(int ms)
		{
			const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
			do
			{
				App.Tick();
				std::this_thread::sleep_for(std::chrono::milliseconds(5));
			} while (std::chrono::steady_clock::now() < end);
			App.Tick();
		}

		void Hover(bool inside)
		{
			App.Platform.MousePosition = inside ? FVec2(400, 300) : FVec2(-10, -10);
			App.Tick();
		}

		f32 Redness() const { return Button->Background().GetColor().r; }

		Ref<FAnimation> Running() { return App.App->FindAnimation(Button, "Background"); }
	};

#define ANIMATED_BUTTON(...) \
	FUSION_STYLE(FButton, "Animated", Background) \
	{ \
		Background = FColor(0, 0, 0); \
		FUSION_ON(Hovered) { Background = FColor(1, 0, 0); } \
		FTransition transition = __VA_ARGS__; \
		Transition(Background, transition); \
	}

	static FTransition DelayedTween()
	{
		FTransition transition = FTransition::MakeTween(0.1f);
		transition.Tween.Delay = 0.2f;
		return transition;
	}

	static FTransition DelayedSpring()
	{
		FTransition transition = FTransition::MakeSpring(2000.0f, 90.0f);
		transition.Spring.Delay = 0.2f;
		return transition;
	}

	TEST_F(TransitionTest, LeavingAfterItFinishesReturnsToNormal)
	{
		Open(FUSION_STYLE_SHEET { ANIMATED_BUTTON(DelayedTween()) });

		Hover(true);
		Wait(500);
		EXPECT_FLOAT_EQ(Redness(), 1);

		Hover(false);
		Wait(500);
		EXPECT_FLOAT_EQ(Redness(), 0);
	}

	TEST_F(TransitionTest, LeavingDuringTheDelayReturnsToNormal)
	{
		Open(FUSION_STYLE_SHEET { ANIMATED_BUTTON(DelayedTween()) });

		Hover(true);
		Hover(false);
		Wait(500);
		EXPECT_FLOAT_EQ(Redness(), 0);
	}

	TEST_F(TransitionTest, LeavingDuringASpringsDelayReturnsToNormal)
	{
		Open(FUSION_STYLE_SHEET { ANIMATED_BUTTON(DelayedSpring()) });

		Hover(true);
		Hover(false);
		Wait(500);
		EXPECT_NEAR(Redness(), 0, 0.01f);
	}

	TEST_F(TransitionTest, UnrelatedStateDoesNotRestartIt)
	{
		Open(FUSION_STYLE_SHEET { ANIMATED_BUTTON(FTransition::MakeTween(0.2f)) });

		Hover(true);
		Wait(50);
		Ref<FAnimation> animation = Running();
		ASSERT_EQ(animation->GetState(), EAnimationState::Playing);

		Button->Enabled(false); // Has no color of its own, so the target stays red
		EXPECT_EQ(Running(), animation);
	}

	TEST_F(TransitionTest, StyleWithoutATransitionCancelsIt)
	{
		Open(FUSION_STYLE_SHEET
		{
			ANIMATED_BUTTON(DelayedTween())
			FUSION_STYLE(FButton, "Plain", Background)
			{
				Background = FColor(0.5f, 0, 0);
			}
		});

		Hover(true);
		Button->Style("Plain");
		Wait(500);
		EXPECT_FLOAT_EQ(Redness(), 0.5f);
	}

	TEST(StylePropertyTest, DefaultIsUsedWithoutAStyle)
	{
		TStyleProperty<f32> property;
		property.SetDefault(8);
		EXPECT_EQ(property.Get(), 8);
	}

	TEST(StylePropertyTest, StyleCoversTheDefault)
	{
		TStyleProperty<f32> property;
		property.SetDefault(8);

		property.SetStyled(12);
		EXPECT_EQ(property.Get(), 12);

		property.ResetToDefault();
		EXPECT_EQ(property.Get(), 8);
	}

	TEST(StylePropertyTest, InlineCoversTheStyle)
	{
		TStyleProperty<f32> property;
		property.SetStyled(12);
		property.SetInline(20);
		EXPECT_EQ(property.Get(), 20);
	}

	TEST(StylePropertyTest, StyleChangesUnderAnInlineValueShowOnceItIsCleared)
	{
		TStyleProperty<f32> property;
		property.SetDefault(8);
		property.SetStyled(12);
		property.SetInline(20);

		property.SetStyled(16);
		EXPECT_EQ(property.Get(), 20);
		property.ClearInline();
		EXPECT_EQ(property.Get(), 16);

		property.SetInline(20);
		property.ResetToDefault();
		EXPECT_EQ(property.Get(), 20);
		property.ClearInline();
		EXPECT_EQ(property.Get(), 8);
	}

	TEST(StylePropertyTest, InlineZeroIsStillAValue)
	{
		TStyleProperty<f32> property;
		property.SetStyled(12);
		property.SetInline(0);
		EXPECT_EQ(property.Get(), 0);
	}
}
