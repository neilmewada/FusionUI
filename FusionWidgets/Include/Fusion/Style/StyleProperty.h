#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    template<class T>
    struct TStyleProperty
    {
    public:

        TStyleProperty() = default;
        
        const T& Get() const
        {
            return m_Inline.HasValue() ? *m_Inline : m_Styled;
        }

        void ResetToDefault()
        {
            m_Styled = m_Default;
        }

        //! @brief Only for constructors, because it replaces the style's value too.
        void SetDefault(const T& value)
        {
            m_Default = value;
            m_Styled = value;
        }

        void SetStyled(const T& value)
        {
            m_Styled = value;
        }

        void SetInline(const T& value)
        {
            m_Inline = value;
        }

        void ClearInline()
        {
            m_Inline.Reset();
        }

    private:

        T m_Default{};
        T m_Styled{};
        TLazyOptional<T> m_Inline;
    };
    
} // namespace Fusion
