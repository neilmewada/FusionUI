#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <functional>

#define FUSION_DELEGATE_TYPE(SignalType, ReturnType, ...) using SignalType = ::Fusion::FDelegate<ReturnType(__VA_ARGS__)>;

//! @brief Binds a method to a signal or a delegate. The object is held weakly.
#define FUSION_HANDLER(Object, Method) \
    ::Fusion::Internal::MakeMethodHandler(Object, &::Fusion::TPtrType<decltype(Object)>::Type::Method)

namespace Fusion
{
    namespace Internal
    {
        template<typename TObject, typename TMethod>
        struct FMethodHandler
        {
            Ref<TObject> Target = nullptr;
            TMethod FuncPtr = nullptr;
        };

        // Casts the method to TObject's own class, so inherited methods get the same type as its own.
        template<typename TObject, typename TMethod>
        auto MakeMethodHandler(Ref<TObject> object, TMethod method)
        {
            using TCastedMethod = typename TMemberFunctionCast<TObject, TMethod>::TCastedFuncSignature;

            return FMethodHandler<TObject, TCastedMethod>{ object, method };
        }

        template<typename TObject, typename TMethod>
        auto MakeMethodHandler(TObject* object, TMethod method)
        {
            return MakeMethodHandler(Ref<TObject>(object), method);
        }
    }

    template<typename TSignature>
    class FDelegate;

    template<typename TReturn, typename... TArgs>
    class FDelegate<TReturn(TArgs...)>
    {
    public:
        using FunctionType = std::function<TReturn(TArgs...)>;

        FDelegate() = default;

        FDelegate(std::nullptr_t) {}

        // Without the check this would also copy non-const delegates, and the copy would lose its target.
        template<typename TCallable>
            requires (!std::is_same_v<std::remove_cvref_t<TCallable>, FDelegate>)
        FDelegate(TCallable&& callable)
            : m_Function(std::forward<TCallable>(callable))
        {
        }

        template<typename TObject, typename TMethod>
        FDelegate(Internal::FMethodHandler<TObject, TMethod> handler)
        {
            Bind(handler.Target, handler.FuncPtr);
        }

        FDelegate(const FDelegate&)            = default;
        FDelegate(FDelegate&&)                 = default;
        FDelegate& operator=(const FDelegate&) = default;
        FDelegate& operator=(FDelegate&&)      = default;

        template<typename TCallable>
            requires (!std::is_same_v<std::remove_cvref_t<TCallable>, FDelegate>)
        FDelegate& operator=(TCallable&& callable)
        {
            m_Function = std::forward<TCallable>(callable);
            m_Target = nullptr;
            m_bHasTarget = false;
            return *this;
        }

        template<typename TObject, typename TMethod>
        FDelegate& operator=(Internal::FMethodHandler<TObject, TMethod> handler)
        {
            Unbind(); // Bind() does nothing if the object is null.
            Bind(handler.Target, handler.FuncPtr);
            return *this;
        }

        FDelegate& operator=(std::nullptr_t)
        {
            m_Function = nullptr;
            m_Target = nullptr;
            m_bHasTarget = false;
            return *this;
        }

        // Bind a lambda or free function
        template<typename TCallable>
        void Bind(TCallable&& callable)
        {
            m_Function = std::forward<TCallable>(callable);
            m_Target = nullptr;
            m_bHasTarget = false;
        }

        // Bind a non-const member function
        template<TObjectType TObject, typename TMethod>
        void Bind(TObject* object, TMethod method)
        {
            Ref<TObject> ref = object;
            if (ref.IsNull())
                return;

            m_Target = ref;
            m_bHasTarget = true;

            m_Function = [weakTarget = m_Target, method](TArgs... args) -> TReturn
            {
                Ref<FObject> target = weakTarget.Lock();
                FUSION_ASSERT(target.IsValid(), "Delegate called on a destroyed object!");

                Ref<TObject> casted = FObject::CastTo<TObject>(target);

                if constexpr (std::is_invocable_v<TMethod, TObject*, TArgs...>)
                    return (casted.Get()->*method)(std::forward<TArgs>(args)...);
                else
                    return (casted.Get()->*method)();
            };
        }

        // Bind a non-const member function via Ref<T>
        template<TObjectType TObject, typename TMethod>
        void Bind(Ref<TObject> object, TMethod method)
        {
            if (object.IsNull())
                return;

            m_Target = object;
            m_bHasTarget = true;

            m_Function = [weakTarget = m_Target, method]([[maybe_unused]] TArgs... args) -> TReturn
            {
                Ref<FObject> target = weakTarget.Lock();
                FUSION_ASSERT(target.IsValid(), "Delegate called on a destroyed object!");

                Ref<TObject> casted = FObject::CastTo<TObject>(target);

                if constexpr (std::is_invocable_v<TMethod, TObject*, TArgs...>)
                    return (casted.Get()->*method)(std::forward<TArgs>(args)...);
                else
                    return (casted.Get()->*method)();
            };
        }

        // Bind a non-const member function via Ref<T>
        template<TObjectType TObject, typename TMethod>
        void Bind(WeakRef<TObject> object, TMethod method)
        {
            Ref<FObject> ref = object.Lock();

            if (ref.IsNull())
                return;

            m_Target = object;
            m_bHasTarget = true;

            m_Function = [weakTarget = m_Target, method](TArgs... args) -> TReturn
            {
                Ref<FObject> target = weakTarget.Lock();
                FUSION_ASSERT(target.IsValid(), "Delegate called on a destroyed object!");

                Ref<TObject> casted = FObject::CastTo<TObject>(target);

                if constexpr (std::is_invocable_v<TMethod, TObject*, TArgs...>)
                    return (casted.Get()->*method)(std::forward<TArgs>(args)...);
                else
                    return (casted.Get()->*method)();
            };
        }

        bool IsBound() const { return static_cast<bool>(m_Function) && (!m_bHasTarget || m_Target.IsValid()); }

        explicit operator bool() const { return IsBound(); }

        TReturn operator()(TArgs... args) const
        {
            return m_Function(std::forward<TArgs>(args)...);
        }

        TReturn Execute(TArgs... args) const
        {
            return m_Function(std::forward<TArgs>(args)...);
        }

        // Calls the delegate only if it is bound. Returns true if it was called.
        // Only usable when TReturn is void.
        [[maybe_unused]] bool ExecuteIfBound(TArgs... args) const requires std::is_void_v<TReturn>
        {
            if (!IsBound())
                return false;
            m_Function(std::forward<TArgs>(args)...);
            return true;
        }

        void Unbind() { m_Function = nullptr; }

        const FunctionType& GetFunction() const { return m_Function; }

        Ref<FObject> GetTarget() const { return m_Target.Lock(); }

    private:
        FunctionType m_Function;
        WeakRef<FObject> m_Target;
        bool m_bHasTarget = false;
    };

} // namespace Fusion
