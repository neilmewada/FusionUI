#pragma once

namespace Fusion
{

    //! @brief What the tween and spring builders have in common.
    template<typename T>
    class FAnimationBuilder
    {
    public:

        // TSelf&&, so that these can be the first call on the builder that FAnimate_Tween returns.

        template<typename TSelf>
        auto& Delay(this TSelf&& self, f32 d) { self.delay = d; return static_cast<TSelf&>(self); }

        template<typename TSelf>
        auto& OnComplete(this TSelf&& self, std::function<void()> cb) { self.onComplete = MoveTemp(cb); return static_cast<TSelf&>(self); }

    protected:

        template<class TWidget, class TGetter, class TSetter>
        FAnimationBuilder(FName name, TWidget* target, TGetter get, TSetter set)
            : name(MoveTemp(name))
            , owner(target)
            , application(target->GetApplication())
            , setter([target, set](const T& value) { set(*target, value); })
            , getter([target, get]() -> T { return get(*target); })
        {
            FUSION_ASSERT(application.IsValid(), "FAnimate was used on a widget that does not have an FApplicationInstance!");
        }

        void SetupAnimation(FAnimation& animation) const
        {
            animation.AssignOwner(owner);
            animation.SetDelay(delay);

            if (onComplete)
                animation.OnComplete().Add(onComplete);
        }

        FName                         name;
        Ref<FObject>                  owner;
        Ref<FApplicationInstance>     application;
        std::function<void(const T&)> setter;
        std::function<T()>            getter;
        f32                           delay = 0.0f;
        std::function<void()>         onComplete;
    };

    template<typename T>
    class FTweenBuilder : public FAnimationBuilder<T>
    {
    public:

        template<class TWidget, class TGetter, class TSetter>
        FTweenBuilder(FName name, TWidget* target, TGetter get, TSetter set)
            : FAnimationBuilder<T>(MoveTemp(name), target, get, set)
        {}

        //! @brief Starts from the property's current value if this isn't called.
        FTweenBuilder& From(T value) { fromValue = MoveTemp(value); return *this; }
        FTweenBuilder& To(T value) { toValue = MoveTemp(value); return *this; }
        FTweenBuilder& Duration(f32 d) { duration = d; return *this; }
        FTweenBuilder& Easing(FEasingCurve e) { easing = e; return *this; }
        FTweenBuilder& Loop(EAnimationLoopMode m) { loopMode = m; return *this; }

        Ref<FAnimation> Build(Ref<FObject> outer)
        {
            T from = fromValue.has_value() ? *fromValue : this->getter();

            Ref<FTweenAnimation> anim = NewObject<FTweenAnimation>(outer.Get(), this->name);
            this->SetupAnimation(*anim);
            anim->SetInterpolator(MoveTemp(from), toValue, easing, this->setter);
            anim->SetDuration(duration);
            anim->SetLoopMode(loopMode);
            return anim;
        }

        Ref<FAnimation> Play() { return Play(this->name); }

        Ref<FAnimation> Play(FName slot)
        {
            if (!this->owner.IsValid())
                return nullptr;
            this->name = slot;

            Ref<FAnimation> anim = Build(this->owner);
            this->application->PlayAnimation(anim, this->owner, slot);
            return anim;
        }

    private:

        std::optional<T>              fromValue;
        T                             toValue{};
        FEasingCurve                  easing = EEasingType::EaseInOutCubic;
        f32                           duration = 0.3f;
        EAnimationLoopMode            loopMode = EAnimationLoopMode::Once;
    };

    template<typename T>
    class FSpringBuilder : public FAnimationBuilder<T>
    {
    public:

        template<class TWidget, class TGetter, class TSetter>
        FSpringBuilder(FName name, TWidget* target, TGetter get, TSetter set)
            : FAnimationBuilder<T>(MoveTemp(name), target, get, set)
        {}

        FSpringBuilder& Target(T t) { targetValue = MoveTemp(t); return *this; }
        FSpringBuilder& Stiffness(f32 s) { stiffness = s; return *this; }
        FSpringBuilder& Damping(f32 d) { damping = d; return *this; }
        FSpringBuilder& SettleEpsilon(f32 e) { settleEpsilon = e; return *this; }
        FSpringBuilder& Owner(Ref<FObject> o) { this->owner = MoveTemp(o); return *this; }

        Ref<FAnimation> Build(Ref<FObject> outer)
        {
            if (!targetValue.has_value())
                return nullptr;

            Ref<FSpringAnimation> anim = NewObject<FSpringAnimation>(outer.Get(), this->name);
            this->SetupAnimation(*anim);
            anim->m_Stiffness = stiffness;
            anim->m_Damping = damping;
            anim->m_SettleEpsilon = settleEpsilon;
            anim->SetSpring(this->getter(), *targetValue, this->setter);
            return anim;
        }

        Ref<FAnimation> Play() { return Play(this->name); }

        Ref<FAnimation> Play(FName slot)
        {
            if (!targetValue.has_value() || !this->owner.IsValid())
                return nullptr;
            this->name = slot;

            Ref<FAnimation> previous = this->application->FindAnimation(this->owner, slot);
            Ref<FAnimation> anim = Build(this->owner);

            // A delayed spring waits at rest, so it has no speed to keep.
            if (auto* spring = dynamic_cast<FSpringAnimation*>(previous.Get()); spring && this->delay <= 0.0f)
                static_cast<FSpringAnimation*>(anim.Get())->template ContinueFrom<T>(*spring);

            this->application->PlayAnimation(anim, this->owner, slot);
            return anim;
        }

    private:

        std::optional<T>              targetValue;
        f32                           stiffness = 200.0f;
        f32                           damping = 20.0f;
        f32                           settleEpsilon = 0.001f;
    };

    class FAnimate
    {
    public:

        //! @brief The value that an unfinished animation will leave in a property.
        //! Null if nothing is running, or if it loops and so never arrives.
        template<typename T, class TWidgetType>
        static const T* FindTarget(TWidgetType* widget, FName propertyName)
        {
            Ref<FApplicationInstance> application = widget->GetApplication();
            if (!application)
                return nullptr;

            Ref<FAnimation> animation = application->FindAnimation(widget, propertyName);
            if (!animation || animation->GetLoopMode() != EAnimationLoopMode::Once)
                return nullptr;

            if (animation->GetState() != EAnimationState::Playing && animation->GetState() != EAnimationState::Paused)
                return nullptr;

            if (auto* tween = dynamic_cast<FTweenAnimation*>(animation.Get()))
                return tween->template GetTarget<T>();
            if (auto* spring = dynamic_cast<FSpringAnimation*>(animation.Get()))
                return spring->template GetTarget<T>();
            return nullptr;
        }

        // Used by FAnimate_Tween and FAnimate_Spring.

        template<class TPtr, class TGetter, class TSetter>
        static auto Tween(FName name, const TPtr& widget, TGetter get, TSetter set)
        {
            return MakeBuilder<FTweenBuilder>(MoveTemp(name), TPtrType<TPtr>::GetRawPtr(widget), get, set);
        }

        template<class TPtr, class TGetter, class TSetter>
        static auto Spring(FName name, const TPtr& widget, TGetter get, TSetter set)
        {
            return MakeBuilder<FSpringBuilder>(MoveTemp(name), TPtrType<TPtr>::GetRawPtr(widget), get, set);
        }

    private:

        template<template<typename> class TBuilder, class TWidget, class TGetter, class TSetter>
        static auto MakeBuilder(FName name, TWidget* target, TGetter get, TSetter set)
        {
            FUSION_ASSERT(target != nullptr, "FAnimate was used on a null widget!");

            using T = std::remove_cvref_t<std::invoke_result_t<TGetter, const TWidget&>>;
            return TBuilder<T>(MoveTemp(name), target, get, set);
        }

    };
    
} // namespace Fusion

