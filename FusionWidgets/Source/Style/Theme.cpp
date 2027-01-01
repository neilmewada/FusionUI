#include "Fusion/Widgets.h"

namespace Fusion
{
	FTheme::FTheme(Ref<FTheme> parent) : m_Parent(parent)
	{
		m_EmptyStyle = NewObject<FStyle>(nullptr);
	}

	void FTheme::SetParent(Ref<FTheme> parent)
	{
		if (parent != this)
		{
			m_Parent = parent;
		}
	}

	Ref<FStyle> FTheme::FindStyle(const FName& name) const
	{
		auto it = m_Styles.Find(name);
		if (it != m_Styles.End() && it->second)
		{
			return it->second;
		}
		if (Ref<FTheme> parent = m_Parent.Lock())
		{
			return parent->FindStyle(name);
		}
		return nullptr;
	}

	void FTheme::WarnMissingStyle(const FName& name)
	{
		if (m_WarnedStyles.Contains(name))
			return;

		m_WarnedStyles.Add(name);
		FUSION_LOG_WARNING("Style", "Style '{}' was not found in the theme.", name);
	}

	void FTheme::WarnMissingVariable(const FName& name) const
	{
		FUSION_LOG_WARNING("Style", "Theme variable '{}' has no value in {}.", name, GetClassName());
	}

	void FTheme::ClearAll()
	{
		m_Styles.Clear();
		m_WarnedStyles.Clear();
	}

	FStyle& FTheme::Style(const FName& name)
	{
		Ref<FStyle> style;

		auto it = m_Styles.Find(name);
		if (it != m_Styles.End() && it->second)
		{
			style = it->second;
		}
		else
		{
			style = NewObject<FStyle>(nullptr);
			style->m_Theme = Ref(this);

			m_Styles[name] = style;
		}

		return *style;
	}
} // namespace Fusion
