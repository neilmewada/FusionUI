#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FTheme;
    class FWidget;

    template<typename T>
    struct FStyleValue
    {
    private:
	    
        std::optional<T> m_Default;
        TArray<TPair<EStyleState, T>> m_Overrides;

    public:

        void Add(const T& value, EStyleState state)
        {
	        for (int i = 0; i < m_Overrides.Size(); i++)
	        {
		        if (m_Overrides[i].first == state)
		        {
                    m_Overrides.RemoveAt(i);
                    break;
		        }
	        }

            if (state == EStyleState::Default)
            {
                m_Default = value;
            }
            else
            {
                m_Overrides.Add({ state, value });
            }
        }

        //! @brief Returns null if there is no value for these states.
        const T* Resolve(EStyleState activeStates) const
        {
            ZoneScoped;

            const T* best = m_Default.has_value() ? &*m_Default : nullptr;

            if (activeStates == EStyleState::Default)
                return best;

            int bestBits = 0; // m_Default is the floor; overrides need ≥1 bit to beat it

            for (const auto& [mask, value] : m_Overrides)
            {
                if (mask == EStyleState::Default)
                    continue; // m_Default handles the zero-mask case

                if (!FEnumHasAllFlags(activeStates, mask))
                    continue; // mask must be fully satisfied by active states

                int bits = std::popcount((u32)mask);

                // A disabled widget can still be hovered or pressed, but must look disabled.
                if (FEnumHasFlag(mask, EStyleState::Disabled))
                    bits += 32; // More than the number of states

                if (bits >= bestBits) // >= : later entry wins on tie (CSS source-order rule)
                {
                    best = &value;
                    bestBits = bits;
                }
            }

            return best;
        }
    };

    class FUSIONWIDGETS_API FStyle : public FObject
    {
        FUSION_CLASS(FStyle, FObject)
    public:

        FStyle& Brush(const FName& propertyName, const FBrush& value, EStyleState state = EStyleState::Default);
        FStyle& Pen(const FName& propertyName, const FPen& value, EStyleState state = EStyleState::Default);
        FStyle& Color(const FName& propertyName, const FColor& value, EStyleState state = EStyleState::Default);
        FStyle& Shape(const FName& propertyName, const FShape& value, EStyleState state = EStyleState::Default);
        FStyle& Float(const FName& propertyName, f32 value, EStyleState state = EStyleState::Default);
        FStyle& Vec2(const FName& propertyName, const FVec2& value, EStyleState state = EStyleState::Default);
        FStyle& Vec4(const FName& propertyName, const FVec4& value, EStyleState state = EStyleState::Default);
        FStyle& Font(const FName& propertyName, const FFont& value, EStyleState state = EStyleState::Default);
        FStyle& Transform(const FName& propertyName, const FAffineTransform& value, EStyleState state = EStyleState::Default);

        template<typename T> requires std::is_enum_v<T>
        FStyle& Enum(const FName& propertyName, T value, EStyleState state = EStyleState::Default)
        {
            m_EnumValues[propertyName].Add(static_cast<i64>(value), state);
            return *this;
        }

        FStyle& Transition(const FName& propertyName, const FTransition& value);

        template<typename T>
        FStyle& Set(const FName& propertyName, const T& value, EStyleState state = EStyleState::Default)
        {
            if constexpr (std::is_same_v<T, FBrush>)       return Brush(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FPen>)    return Pen(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FColor>)  return Color(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FShape>)  return Shape(propertyName, value, state);
            else if constexpr (std::is_same_v<T, f32>)     return Float(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FVec2>)   return Vec2(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FVec4>)   return Vec4(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FFont>)   return Font(propertyName, value, state);
            else if constexpr (std::is_same_v<T, FAffineTransform>)   return Transform(propertyName, value, state);
            else if constexpr (std::is_enum_v<T>)          return Enum(propertyName, value, state);
            else static_assert(sizeof(T) == 0, "FStyle::Set — unsupported property type");
        }

        FStyle& CopyFrom(const FStyle& other);

        bool TryGet(const FName& propertyName, FBrush& outBrush, EStyleState state);
        bool TryGet(const FName& propertyName, FPen& outPen, EStyleState state);
        bool TryGet(const FName& propertyName, FColor& outColor, EStyleState state);
        bool TryGet(const FName& propertyName, FShape& outShape, EStyleState state);
        bool TryGet(const FName& propertyName, f32& outFloat, EStyleState state);
        bool TryGet(const FName& propertyName, FVec2& outVec2, EStyleState state);
        bool TryGet(const FName& propertyName, FVec4& outVec4, EStyleState state);
        bool TryGet(const FName& propertyName, FFont& outFont, EStyleState state);
        bool TryGet(const FName& propertyName, FAffineTransform& outTransform, EStyleState state);

        template<typename T> requires std::is_enum_v<T>
        bool TryGet(const FName& propertyName, T& outEnum, EStyleState state)
        {
            i64 value = 0;
            if (!TryGetFrom(m_EnumValues, propertyName, value, state))
                return false;
            outEnum = static_cast<T>(value);
            return true;
        }

        bool TryGetTransition(const FName& propertyName, FTransition& outTransition);

    private:

        //! @brief Returns false if the style has no value for this state, so that the property goes back to its default.
        template<typename T>
        static bool TryGetFrom(const THashMap<FName, FStyleValue<T>>& values, const FName& propertyName, T& outValue, EStyleState state)
        {
            auto it = values.Find(propertyName);
            if (it == values.End())
                return false;

            const T* value = it->second.Resolve(state);
            if (!value)
                return false;

            outValue = *value;
            return true;
        }

        WeakRef<FTheme> m_Theme;

        THashMap<FName, FStyleValue<FBrush>> m_BrushValues;
        THashMap<FName, FStyleValue<FPen>>   m_PenValues;
        THashMap<FName, FStyleValue<FColor>> m_ColorValues;
        THashMap<FName, FStyleValue<FShape>> m_ShapeValues;
        THashMap<FName, FStyleValue<f32>>    m_FloatValues;
        THashMap<FName, FStyleValue<FVec2>>  m_Vec2Values;
        THashMap<FName, FStyleValue<FVec4>>  m_Vec4Values;
        THashMap<FName, FStyleValue<FFont>>  m_FontValues;
        THashMap<FName, FStyleValue<FAffineTransform>>  m_TransformValues;
        THashMap<FName, FStyleValue<i64>>    m_EnumValues; // One map for every enum type
        THashMap<FName, FTransition>         m_PropertyTransitions;

        friend class FTheme;
    };
    
} // namespace Fusion
