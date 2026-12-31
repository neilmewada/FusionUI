#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <type_traits>
#include <utility>

#include "Fusion/Misc/Assert.h"
#include "Fusion/Misc/Exception.h"
#include "Fusion/Templates/Templates.h"

namespace Fusion
{
    //! @brief Like std::optional, but only as large as a pointer. The value is allocated when it is first set.
    //!        Use it for values that are usually empty. It can be moved, but not copied.
    template<typename T>
    class TLazyOptional
    {
        static_assert(std::is_same_v<T, std::remove_cvref_t<T>>, "TLazyOptional: T must not be const, volatile or a reference");

    public:

        // ----------------------------------------------------------------
        // Construction / Assignment
        // ----------------------------------------------------------------

        TLazyOptional() = default;

        TLazyOptional(const TLazyOptional&) = delete;
        TLazyOptional& operator=(const TLazyOptional&) = delete;

        TLazyOptional(TLazyOptional&&) noexcept = default;
        TLazyOptional& operator=(TLazyOptional&&) noexcept = default;

        TLazyOptional& operator=(const T& value) { Assign(value); return *this; }
        TLazyOptional& operator=(T&& value)      { Assign(std::move(value)); return *this; }

        // ----------------------------------------------------------------
        // Access
        // ----------------------------------------------------------------

        bool HasValue() const { return m_Value.Get() != nullptr; }
        explicit operator bool() const { return HasValue(); }

        T&       Get()       { CheckHasValue(); return *m_Value.Get(); }
        const T& Get() const { CheckHasValue(); return *m_Value.Get(); }

        T&       operator*()        { return Get(); }
        const T& operator*()  const { return Get(); }

        T*       operator->()       { return &Get(); }
        const T* operator->() const { return &Get(); }

        //! @brief Also frees the memory.
        void Reset() { m_Value.Reset(nullptr); }

    private:

        template<typename TValue>
        void Assign(TValue&& value)
        {
            // Reuses the allocation, because an animation sets a new value every frame.
            if (HasValue())
                *m_Value.Get() = std::forward<TValue>(value);
            else
                m_Value.Reset(new T(std::forward<TValue>(value)));
        }

        void CheckHasValue() const
        {
            FUSION_ASSERT_THROW(HasValue(), FNullPointerException, "TLazyOptional: accessed while empty");
        }

        TUniquePtr<T> m_Value;
    };

} // namespace Fusion
