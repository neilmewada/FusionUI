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

        const T& GetDefault() const { return m_Default; }

        //! @brief The style's value, even if an inline value covers it.
        const T& GetStyled() const { return m_Styled; }

        bool HasInline() const { return m_Inline.HasValue(); }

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
