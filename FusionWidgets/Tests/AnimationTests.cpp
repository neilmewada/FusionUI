#include "Support/WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <chrono>
#include <thread>

namespace Fusion::Tests
{
	class AnimationTest : public FWidgetTest
	{
	protected:

		FTestApp App;
		Ref<FLabel> Owner = NewObject<FLabel>(nullptr);
		f32 Value = 0;

		//! @brief Moves Value from 0 to `to`.
		Ref<FAnimation> Play(f32 duration, f32 to = 1)
		{
			// Owned by the widget, like the animations FAnimate makes.
			Ref<FTweenAnimation> animation = NewObject<FTweenAnimation>(Owner.Get(), "Value");
			animation->AssignOwner(Owner);
			animation->SetInterpolator<f32>(0, to, EEasingType::Linear, [this](const f32& value) { Value = value; });
			animation->SetDuration(duration);
			App.App->PlayAnimation(animation, Owner, "Value");
			return animation;
		}

		void WaitAndTick(int ms)
		{
			App.Tick(); // The first tick's delta can be long
			std::this_thread::sleep_for(std::chrono::milliseconds(ms));
			App.Tick();
		}
	};

	TEST_F(AnimationTest, FinishedAnimationIsDestroyed)
	{
		App.Tick();
		const u32 subobjects = Owner->GetSubobjectCount();
		WeakRef<FAnimation> animation = Play(0.02f);
		WaitAndTick(50);

		EXPECT_FLOAT_EQ(Value, 1);
		EXPECT_FALSE(animation.IsValid());
		EXPECT_EQ(Owner->GetSubobjectCount(), subobjects);
		EXPECT_FALSE(App.App->FindAnimation(Owner, "Value").IsValid());
	}

	TEST_F(AnimationTest, RunningAnimationIsKept)
	{
		App.Tick();
		WeakRef<FAnimation> animation = Play(60);
		WaitAndTick(20);

		EXPECT_TRUE(animation.IsValid());
		EXPECT_TRUE(App.App->FindAnimation(Owner, "Value").IsValid());
	}

	TEST_F(AnimationTest, TerminatedAnimationIsDestroyed)
	{
		App.Tick();
		WeakRef<FAnimation> animation = Play(60);
		App.App->TerminateAnimation(Owner, "Value");
		App.Tick();

		EXPECT_FALSE(animation.IsValid());
	}

	TEST_F(AnimationTest, AnimationReplacingATerminatedOneIsKept)
	{
		App.Tick();
		Play(60);
		App.App->TerminateAnimation(Owner, "Value");
		WeakRef<FAnimation> second = Play(60);
		App.Tick();

		EXPECT_TRUE(second.IsValid());
	}

	TEST_F(AnimationTest, AnimationOfADestroyedWidgetIsDestroyed)
	{
		App.Tick();
		WeakRef<FAnimation> animation = Play(60);
		Owner = nullptr;
		App.Tick();

		EXPECT_FALSE(animation.IsValid());
	}

	TEST_F(AnimationTest, AnimationStartedOnCompleteIsKept)
	{
		App.Tick();
		WeakRef<FAnimation> second;
		Play(0.02f)->OnComplete().Add([&] { second = Play(60, 5); });
		WaitAndTick(50);

		ASSERT_TRUE(second.IsValid());
		WaitAndTick(20);
		EXPECT_TRUE(second.IsValid());
	}

	class AnimateMacroTest : public FWidgetTest
	{
	protected:

		//! @brief The widget's type is a template parameter, which the macros must support.
		template<typename TPtr>
		static void SetPaddingWithATween(const TPtr& widget)
		{
			FAnimate_Tween(widget, Padding).To(FMargin(7, 7, 7, 7)).Duration(0.1f).Play()->Tick(1);
		}
	};

	TEST_F(AnimateMacroTest, WorksInTemplatesWithAnyPointer)
	{
		Ref<FButton> button = NewObject<FButton>(nullptr);
		Show(button);

		SetPaddingWithATween(button);
		EXPECT_EQ(button->Padding(), FMargin(7, 7, 7, 7));

		button->Padding(FMargin());
		SetPaddingWithATween(button.Get());
		EXPECT_EQ(button->Padding(), FMargin(7, 7, 7, 7));
	}

	TEST_F(AnimateMacroTest, WorksOnForwardedProperties)
	{
		Ref<FTextButton> button = NewObject<FTextButton>(nullptr);
		Show(button);

		FAnimate_Tween(button, TextColor).To(FColors::Red).Duration(0.1f).Play()->Tick(1);
		EXPECT_EQ(button->TextColor(), FColors::Red);
	}

	TEST_F(AnimateMacroTest, WidgetOutsideAnApplicationAsserts)
	{
		Ref<FButton> button = NewObject<FButton>(nullptr);
		EXPECT_THROW(FAnimate_Tween(button, Padding), FException);
		EXPECT_THROW(FAnimate_Spring(button, Padding), FException);

		Ref<FButton> missing;
		EXPECT_THROW(FAnimate_Tween(missing, Padding), FException);
	}

	TEST_F(AnimateMacroTest, SharedOptionsKeepTheBuilderType)
	{
		Ref<FButton> button = NewObject<FButton>(nullptr);
		Show(button);

		int completed = 0;
		auto onComplete = [&] { completed++; };

		Ref<FAnimation> tween = FAnimate_Tween(button, OutlineOffset).Delay(0.5f).OnComplete(onComplete).To(20).Duration(0.1f).Play();
		tween->Tick(0.4f);
		EXPECT_NE(button->OutlineOffset(), 20);
		tween->Tick(0.2f);
		EXPECT_FLOAT_EQ(button->OutlineOffset(), 20);
		EXPECT_EQ(completed, 1);

		Ref<FAnimation> spring = FAnimate_Spring(button, OutlineOffset).Delay(0.5f).OnComplete(onComplete).Target(50).Play();
		spring->Tick(0.4f);
		EXPECT_FLOAT_EQ(button->OutlineOffset(), 20);
		for (int i = 0; i < 300; i++)
			spring->Tick(1.0f / 60.0f);
		EXPECT_NEAR(button->OutlineOffset(), 50, 0.01f);
		EXPECT_EQ(completed, 2);
	}
}
