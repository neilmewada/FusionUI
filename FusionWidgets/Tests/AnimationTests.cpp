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
}
