#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <variant>

namespace Fusion
{
    
	//! @brief The name and type of a theme variable.
    template<typename T>
    struct TThemeKey
    {
        const FStringView Name;

        constexpr TThemeKey(const char* str) : Name(str)
		{}
    };

    //! @brief The value of one variable in a theme. Ex: AccentColor, PrimaryBtnColor, etc.
    class FThemeVariable final
    {
    public:

        template<typename T>
        void Set(const T& value)
        {
            // Not operator=, which may convert to another type. Get<T>() would then not find the value.
            m_Value.template emplace<T>(value);
        }

        //! @brief Returns null if it is empty or holds another type.
        template<typename T>
        const T* Get() const { return std::get_if<T>(&m_Value); }

        bool HasValue() const { return !std::holds_alternative<std::monostate>(m_Value); }

        template<typename T>
        bool HasType() const { return std::holds_alternative<T>(m_Value); }

    private:

        using FValue = std::variant<
            std::monostate,     // Empty
            f32, FVec2, FVec4,  // FMargin is an FVec4
            FColor, FBrush, FPen,
            FShape, FFont,
            FName, FTransition,
			FAffineTransform
        >;

        FValue m_Value;
    };

} // namespace Fusion
