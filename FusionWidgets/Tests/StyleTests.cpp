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
		EXPECT_EQ(*value.Resolve(Disabled | Hovered), 2);
		EXPECT_EQ(*value.Resolve(Disabled | Hovered | Pressed), 2);

		// Among overrides for Disabled, the more specific one still wins.
		value.Add(5, Disabled | Checked);
		EXPECT_EQ(*value.Resolve(Disabled | Checked | Hovered), 5);

		// Nothing changes for an enabled widget.
		EXPECT_EQ(*value.Resolve(Hovered), 3);
		EXPECT_EQ(*value.Resolve(Hovered | Pressed), 4);
		EXPECT_EQ(*value.Resolve(Checked), 1);
	}

	TEST(StyleValueTest, NoValueForAStateIsNull)
	{
		using enum EStyleState;

		FStyleValue<f32> value;
		EXPECT_EQ(value.Resolve(Default), nullptr);
		EXPECT_EQ(value.Resolve(Hovered), nullptr);

		value.Add(3, Hovered);
		EXPECT_EQ(value.Resolve(Default), nullptr);
		EXPECT_EQ(value.Resolve(Pressed), nullptr);
		ASSERT_NE(value.Resolve(Hovered | Pressed), nullptr);
		EXPECT_EQ(*value.Resolve(Hovered | Pressed), 3);
	}

	TEST(StyleValueTest, ZeroIsStillAValue)
	{
		using enum EStyleState;

		FStyleValue<f32> value;
		value.Add(0, Default);
		ASSERT_NE(value.Resolve(Default), nullptr);
		EXPECT_EQ(*value.Resolve(Default), 0);
		ASSERT_NE(value.Resolve(Hovered), nullptr);
		EXPECT_EQ(*value.Resolve(Hovered), 0);
	}

	TEST_F(FWidgetTest, HoverOnlyStyleUsesTheDefaultOtherwise)
	{
		FTestApp app;
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FButton, "HoverOnly", OutlineOffset)
			{
				FUSION_ON(Hovered) { OutlineOffset = 9.0f; }
			}
		});
		app.App->SetRootTheme(theme);

		Ref<FButton> button = NewObject<FButton>(nullptr);
		const f32 defaultOffset = button->OutlineOffset();
		ASSERT_NE(defaultOffset, 0);
		button->Style("HoverOnly");
		app.Platform.MousePosition = FVec2(-10, -10);
		app.Open(button);
		app.Tick(2);
		EXPECT_EQ(button->OutlineOffset(), defaultOffset);

		app.Platform.MousePosition = FVec2(400, 300);
		app.Tick(2);
		EXPECT_EQ(button->OutlineOffset(), 9);

		app.Platform.MousePosition = FVec2(-10, -10);
		app.Tick(2);
		EXPECT_EQ(button->OutlineOffset(), defaultOffset);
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

	//! @brief Counts how often it was set up.
	class FCountingTheme : public FTheme
	{
		FUSION_CLASS(FCountingTheme, FTheme)
	public:

		int InitCount = 0;

	protected:

		void InitStyles() override
		{
			Super::InitStyles();
			InitCount++;

			MergeStyleSheet(FUSION_STYLE_SHEET
			{
				FUSION_STYLE(FButton, "FButton", Background) { Background = FColors::Red; }
			});
		}
	};

	TEST_F(FWidgetTest, ThemeIsSetUpOnlyOnce)
	{
		FTestApp app;
		Ref<FCountingTheme> first = NewObject<FCountingTheme>(nullptr);
		first->Style("AddedByHand");

		app.App->SetRootTheme(first);
		app.App->SetRootTheme(NewObject<FTheme>(nullptr));
		app.App->SetRootTheme(first);

		EXPECT_EQ(first->InitCount, 1);
		EXPECT_TRUE(first->FindStyle("AddedByHand").IsValid());
		EXPECT_TRUE(first->FindStyle("FButton").IsValid());
	}

	TEST_F(FWidgetTest, SwitchingToAThemeWithoutTheStyleBringsBackTheDefaults)
	{
		FTestApp app;
		app.Platform.MousePosition = FVec2(-10, -10);

		Ref<FButton> button = NewObject<FButton>(nullptr);
		ASSERT_EQ(button->Background().GetBrushStyle(), EBrushStyle::None);
		button->OutlineOffset(7);

		Ref<FTheme> theme = NewObject<FCountingTheme>(nullptr);
		app.App->SetRootTheme(theme);
		app.Open(button);
		app.Tick(2);
		ASSERT_EQ(button->Background(), FBrush(FColors::Red));

		app.App->SetRootTheme(NewObject<FTheme>(nullptr));
		EXPECT_EQ(button->Background().GetBrushStyle(), EBrushStyle::None);
		EXPECT_EQ(button->OutlineOffset(), 7); // Set from code, so no theme changes it.

		app.App->SetRootTheme(theme);
		EXPECT_EQ(button->Background(), FBrush(FColors::Red));
	}

	TEST_F(FWidgetTest, ChangingToAStyleThatDoesNotExistBringsBackTheDefaults)
	{
		FTestApp app;
		app.Platform.MousePosition = FVec2(-10, -10);

		Ref<FButton> button = NewObject<FButton>(nullptr);

		app.App->SetRootTheme(NewObject<FCountingTheme>(nullptr));
		app.Open(button);
		app.Tick(2);
		ASSERT_EQ(button->Background(), FBrush(FColors::Red));

		button->Style("DoesNotExist");
		EXPECT_EQ(button->Background().GetBrushStyle(), EBrushStyle::None);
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

	TEST_F(TransitionTest, FinishedAnimationSurvivesHovering)
	{
		Open(FUSION_STYLE_SHEET { ANIMATED_BUTTON(FTransition::MakeTween(0.05f)) });

		FAnimate_Tween(Button, Background).To(FBrush(FColor(0.5f, 0, 0))).Duration(0.05f).Play();
		Wait(150);
		ASSERT_FLOAT_EQ(Redness(), 0.5f);

		Hover(true);
		Wait(150);
		EXPECT_FLOAT_EQ(Redness(), 0.5f);

		Hover(false);
		Wait(150);
		EXPECT_FLOAT_EQ(Redness(), 0.5f);
	}

	TEST_F(FWidgetTest, StyleThatDoesNotSetAPropertyBringsBackItsDefault)
	{
		FTestApp app;
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FButton, "Offset", OutlineOffset)
			{
				OutlineOffset = 9.0f;
			}
			FUSION_STYLE(FButton, "NoOffset", Background)
			{
				Background = FColors::Red;
			}
		});
		app.App->SetRootTheme(theme);

		Ref<FButton> button = NewObject<FButton>(nullptr);
		const f32 defaultOffset = button->OutlineOffset();
		button->Style("Offset");
		app.Open(button);
		app.Tick(2);
		ASSERT_EQ(button->OutlineOffset(), 9);

		button->Style("NoOffset");
		app.Tick(2);
		EXPECT_EQ(button->OutlineOffset(), defaultOffset);
	}

	//! @brief Checks the layout instead of the getter, because the two could once disagree.
	class ScrollbarLayoutTest : public FWidgetTest
	{
	protected:

		FTestApp App;
		Ref<FScrollBox> ScrollBox;
		Ref<FButton> Content;

		void Open()
		{
			Ref<FTheme> theme = NewObject<FTheme>(nullptr);
			theme->MergeStyleSheet(FUSION_STYLE_SHEET
			{
				FUSION_STYLE(FScrollBox, "Thin", ScrollbarThickness)
				{
					ScrollbarThickness = 10.0f;
				}
				FUSION_STYLE(FScrollBox, "Thick", ScrollbarThickness)
				{
					ScrollbarThickness = 40.0f;
					Transition(ScrollbarThickness, FTransition::MakeTween(0.1f));
				}
			});
			App.App->SetRootTheme(theme);

			Content = NewObject<FButton>(nullptr);
			Content->HAlign(EHAlign::Fill);
			Content->MinHeight(2000);

			ScrollBox = NewObject<FScrollBox>(nullptr);
			ScrollBox->Style("Thin");
			ScrollBox->Child(*Content);
			App.Open(ScrollBox);
			App.Tick(2);
			ASSERT_FLOAT_EQ(ThicknessInLayout(), 10);
		}

		void Wait(int ms)
		{
			const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
			while (std::chrono::steady_clock::now() < end)
			{
				App.Tick();
				std::this_thread::sleep_for(std::chrono::milliseconds(5));
			}
			App.Tick();
		}

		f32 ThicknessInLayout() const { return ScrollBox->GetLayoutSize().x - Content->GetLayoutSize().x; }
	};

	TEST_F(ScrollbarLayoutTest, AnimatingAValueSetFromCodeReachesTheLayout)
	{
		Open();
		ScrollBox->ScrollbarThickness(20);
		FAnimate_Tween(ScrollBox, ScrollbarThickness).To(30.0f).Duration(0.05f).Play();
		Wait(150);
		EXPECT_FLOAT_EQ(ThicknessInLayout(), 30);
	}

	TEST_F(ScrollbarLayoutTest, TransitionDoesNotOverwriteAValueSetFromCode)
	{
		Open();
		ScrollBox->Style("Thick");
		App.Tick();
		ASSERT_TRUE(App.App->FindAnimation(ScrollBox, "ScrollbarThickness").IsValid());

		ScrollBox->ScrollbarThickness(20);
		Wait(200);
		EXPECT_FLOAT_EQ(ThicknessInLayout(), 20);
	}

	TEST(StylePropertyTest, DefaultIsUsedWithoutAStyle)
	{
		TStyleProperty<f32> property;
		property.SetDefault(8);
		EXPECT_EQ(property.Get(), 8);
	}

	TEST(BrushTest, EmptyBrushesAreEqual)
	{
		EXPECT_EQ(FBrush(), FBrush());
		EXPECT_NE(FBrush(), FBrush(FColors::Red));
		EXPECT_NE(FBrush(FColors::Red), FBrush());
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

	TEST(SharedGradientTest, CopiesShareTheGradientAndStayEqual)
	{
		const FGradient gradient = FGradient::Linear(0.5f).AddStop(FColors::Red, 0).AddStop(FColors::White, 0.5f).AddStop(FColors::Blue, 1);

		const FBrush brush = gradient;
		FBrush brushCopy = brush;
		EXPECT_EQ(brushCopy, brush);
		EXPECT_EQ(&brushCopy.GetGradient(), &brush.GetGradient());
		EXPECT_EQ(brush, FBrush(gradient)); // the same colors, but not shared

		const FPen pen = FPen::Gradient(gradient, 2);
		const FPen penCopy = pen;
		EXPECT_EQ(penCopy, pen);
		EXPECT_EQ(&penCopy.GetGradient(), &pen.GetGradient());
		EXPECT_EQ(pen, FPen::Gradient(gradient, 2));

		// A new gradient in one copy must not reach the other.
		brushCopy = FGradient(gradient).AddStop(FColors::Black, 1);
		EXPECT_NE(brushCopy, brush);
		EXPECT_EQ(brush.GetGradient(), gradient);
	}

	TEST(SharedGradientTest, WithoutAGradientItReadsAsEmpty)
	{
		const FBrush brush = FColors::Red;
		EXPECT_EQ(brush.GetGradient(), FGradient());
		EXPECT_EQ(FBrush(), FBrush());

		const FPen pen = FPen::Solid(FColors::Red);
		EXPECT_FALSE(pen.HasGradient());
		EXPECT_EQ(pen.GetGradient(), FGradient());
		EXPECT_EQ(pen, FPen::Solid(FColors::Red));
		EXPECT_NE(pen, FPen::Gradient(FGradient::Linear().AddStop(FColors::Red, 0).AddStop(FColors::Blue, 1)));
	}
}
