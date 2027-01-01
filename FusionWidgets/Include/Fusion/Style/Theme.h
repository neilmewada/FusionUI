#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FTheme;

    using FStyleSheet = void(*)(FTheme*);

    class FUSIONWIDGETS_API FTheme : public FObject
    {
        FUSION_CLASS(FTheme, FObject)
    public:

        FTheme(Ref<FTheme> parent = nullptr);

        // - Public API -

        Ref<FTheme> GetParent() const { return m_Parent.Lock(); }

        void SetParent(Ref<FTheme> parent);

        Ref<FStyle> FindStyle(const FName& name) const;

        //! @brief Has no values, so a widget that uses it gets its defaults.
        Ref<FStyle> GetEmptyStyle() const { return m_EmptyStyle; }

        //! @brief Logs a warning, but only once per name, because many widgets can share a style.
        void WarnMissingStyle(const FName& name);

        void ClearAll();

        template<typename T>
        void Set(const TThemeKey<T>& key, const std::type_identity_t<T>& value)
        {
            m_Variables[key.Name].Set<T>(value);
        }
        
        template<typename T>
        T Get(const TThemeKey<T>& key) const
        {
            auto it = m_Variables.Find(key.Name);
            const T* value = it != m_Variables.End() ? it->second.template Get<T>() : nullptr;
            if (!value)
            {
                WarnMissingVariable(key.Name);
                return T{};
            }
            return *value;
        }

        template<typename T>
        T Get(const TThemeKey<T>& key, const T& defaultValue) const
        {
            auto it = m_Variables.Find(key.Name);
            const T* value = it != m_Variables.End() ? it->second.template Get<T>() : nullptr;
            return value ? *value : defaultValue;
        }

        template<typename T>
        bool Has(const TThemeKey<T>& key) const
        {
            auto it = m_Variables.Find(key.Name);
            const T* value = it != m_Variables.End() ? it->second.template Get<T>() : nullptr;
            return value != nullptr;
        }

        // - Builder API -

        FStyle& Style(const FName& name);

        void MergeStyleSheet(FStyleSheet&& styleSheet)
        {
            styleSheet(this);
        }

        // - Lifecycle -

        //! @brief Only works once, so that switching back to a theme keeps what was added to it since.
        void Initialize()
        {
            if (m_Initialized)
                return;

            m_Initialized = true;

            InitVariables();
            InitStyles();
        }

    protected:

        // - Lifecycle -

        // These don't clear anything, because styles can be added to a theme before it is used.
        virtual void InitVariables() {}
        virtual void InitStyles() {}

    private:

        void WarnMissingVariable(const FName& name) const;

        bool m_Initialized = false;

        WeakRef<FTheme> m_Parent;

        Ref<FStyle> m_EmptyStyle;
        THashMap<FName, Ref<FStyle>> m_Styles;
        THashSet<FName> m_WarnedStyles;

        THashMap<FName, FThemeVariable> m_Variables;
    };

} // namespace Fusion
