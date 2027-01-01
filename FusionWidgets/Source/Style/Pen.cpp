#include "Fusion/Widgets.h"

namespace Fusion
{
	// - Implicit ctors -

	FPen::FPen(const FColor& color, f32 thickness, EPenStyle style)
		: m_Color(color), m_Thickness(thickness), m_Style(style)
	{
	}

	FPen::FPen(const FGradient& gradient, f32 thickness, EPenStyle style, const FColor& tint)
		: m_Gradient(gradient), m_Color(tint), m_Thickness(thickness), m_Style(style)
	{
	}

	// - Named factories -

	FPen FPen::Solid(const FColor& color, f32 thickness)
	{
		return FPen(color, thickness, EPenStyle::Solid);
	}

	FPen FPen::Dashed(const FColor& color, f32 thickness, f32 dashLength, f32 dashGap)
	{
		FPen p(color, thickness, EPenStyle::Dashed);
		p.m_DashLength = dashLength;
		p.m_DashGap    = dashGap;
		return p;
	}

	FPen FPen::Dotted(const FColor& color, f32 thickness, f32 dashGap)
	{
		FPen p(color, thickness, EPenStyle::Dotted);
		p.m_DashGap = dashGap;
		return p;
	}

	FPen::FDashPattern FPen::GetDashPattern() const
	{
		constexpr f32 dotLength = 2.0f;
		constexpr f32 smallest = 0.05f; // long enough to have a direction

		f32 length = FMath::Max(m_Style == EPenStyle::Dotted ? dotLength : m_DashLength, 0.0f);
		f32 gap = FMath::Max(m_DashGap, 0.0f);
		f32 phase = m_DashPhase;

		if (m_Cap == EPenCap::Round && m_Style == EPenStyle::Dotted)
		{
			// Only the middle of the dot, because the round ends already make it a circle.
			length = smallest;
			gap += dotLength - smallest;
			phase -= (dotLength - smallest) * 0.5f;
		}
		else if (m_Cap == EPenCap::Round || length + gap < smallest)
		{
			length = FMath::Max(length, smallest);
		}

		phase = std::fmod(phase, length + gap);
		if (phase < 0.0f)
			phase += length + gap;

		const bool startsInDash = phase < length;
		return { length, gap, startsInDash ? phase : phase - length, startsInDash };
	}

	FPen FPen::Gradient(const FGradient& gradient, f32 thickness, const FColor& tint)
	{
		return FPen(gradient, thickness, EPenStyle::Solid, tint);
	}

} // namespace Fusion
