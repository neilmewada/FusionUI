#pragma once

namespace Fusion
{

    // Internal interface — not a CE::Object, never exposed directly
    class IFSpringState
    {
    public:
        virtual void Tick(f32 dt) = 0;
        virtual bool HasSettled() const = 0;
        virtual void JumpToTarget() = 0;
        virtual ~IFSpringState() = default;
    };

    template<typename T>
    class FSpringState : public IFSpringState
    {
    public:

        FSpringState(T current, T target, f32 stiffness, f32 damping, f32 settleEpsilon,
                    std::function<void(const T&)> setter)
            : current(MoveTemp(current))
            , velocity(FAnimatable<T>::Identity())
            , stiffness(stiffness)
            , damping(damping)
            , settleEpsilon(settleEpsilon)
            , setter(MoveTemp(setter))
        {
            SetTarget(MoveTemp(target));
        }

        void SetTarget(T newTarget)
        {
            finalTarget = MoveTemp(newTarget);
            target = finalTarget;

            if constexpr (requires { FAnimatable<T>::PrepareSpring(current, target); })
            {
                FAnimatable<T>::PrepareSpring(current, target);
                SetVelocity(velocity);
            }
        }

        const T& GetTarget() const { return finalTarget; }

        //! @brief Starts from rest instead if the speed doesn't fit, such as a solid color's speed for a gradient.
        void SetVelocity(T value)
        {
            if constexpr (requires { FAnimatable<T>::CanAdd(value, current); })
            {
                if (!FAnimatable<T>::CanAdd(value, current))
                    value = FAnimatable<T>::Identity();
            }
            velocity = MoveTemp(value);
        }

        void JumpToTarget() override { setter(finalTarget); }

        const T& GetVelocity() const { return velocity; }

        void Tick(f32 dt) override
        {
            using A = FAnimatable<T>;

            // Long steps overshoot, so split them. After a stall, resume instead of jumping ahead.
            dt = std::min(dt, 0.064f);
            while (dt > 0.0f)
            {
                const f32 step = std::min(dt, 1.0f / 120.0f);

                // Semi-implicit Euler:
                // force    = stiffness * (target - current) - damping * velocity
                // velocity += force * step
                // current  += velocity * step
                // The force goes first because Add keeps the first brush's type, and it has the new target's.
                const T error = A::Add(target, A::Scale(current, -1.0f));
                const T force = A::Add(A::Scale(error, stiffness), A::Scale(velocity, -damping));
                velocity      = A::Add(A::Scale(force, step), velocity);
                current       = A::Add(current, A::Scale(velocity, step));

                dt -= step;
            }

            setter(current);
        }

        bool HasSettled() const override
        {
            using A = FAnimatable<T>;
            const T error = A::Add(target, A::Scale(current, -1.0f));
            const f32 eps2 = settleEpsilon * settleEpsilon;
            return A::SquaredMagnitude(error)    < eps2 &&
                A::SquaredMagnitude(velocity) < eps2;
        }

    private:
        T current;
        T velocity;
        T target;      // in a form that can be mixed with current
        T finalTarget; // as it was given
        f32 stiffness;
        f32 damping;
        f32 settleEpsilon;
        std::function<void(const T&)> setter;
    };

    class FUSIONWIDGETS_API FSpringAnimation : public FAnimation
    {
	    FUSION_CLASS(FSpringAnimation, FAnimation)
    public:

        FSpringAnimation(FName name);

        template<typename T>
        void SetSpring(T current, T target, std::function<void(const T&)> setter)
        {
            springState.Reset(new FSpringState<T>(
                MoveTemp(current), MoveTemp(target),
                m_Stiffness, m_Damping, m_SettleEpsilon,
                MoveTemp(setter)));
        }

        template<typename T>
        void SetTarget(T newTarget)
        {
            if (auto* s = dynamic_cast<FSpringState<T>*>(springState.Get()))
                s->SetTarget(MoveTemp(newTarget));
        }

        //! @brief Returns null if this doesn't animate a T.
        template<typename T>
        const T* GetTarget() const
        {
            auto* state = dynamic_cast<const FSpringState<T>*>(springState.Get());
            return state ? &state->GetTarget() : nullptr;
        }

        //! @brief Keeps moving at the speed of the spring this one replaces.
        template<typename T>
        void ContinueFrom(const FSpringAnimation& previous)
        {
            auto* from = dynamic_cast<const FSpringState<T>*>(previous.springState.Get());
            auto* to = dynamic_cast<FSpringState<T>*>(springState.Get());
            if (from && to && previous.m_State == EAnimationState::Playing)
                to->SetVelocity(from->GetVelocity());
        }

        void Tick(f32 dt) override;

        void Apply(f32) override {} // Unused — spring drives its own apply in Tick

    protected:

        f32 m_Stiffness = 200.0f;

        f32 m_Damping = 20.0f;

        f32 m_SettleEpsilon = 0.001f;

    private:

        TUniquePtr<IFSpringState> springState; // Runtime-only — holds current, velocity, target, setter

        template<typename T>
        friend class FSpringBuilder;
    };
    
} // namespace Fusion
