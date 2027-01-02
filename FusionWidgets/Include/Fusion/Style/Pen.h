#pragma once

namespace Fusion
{
	enum class EPenStyle : u32
	{
		None,
		Solid,
		Dashed, // Uses dashLength and dashGap
		Dotted  // Uses dashLength and dashGap (typically dashLength == thickness for round dots)
	};
	FUSION_ENUM_CLASS(EPenStyle);

	//! @brief How the open ends of a line look, and the ends of each dash.
	enum class EPenCap : u32
	{
		Flat,
		Round  // Adds a half circle, so lines and dashes get longer by the thickness, and dots are circles
	};
	FUSION_ENUM_CLASS(EPenCap);

	enum class EGradientSpace : u32
	{
		ArcLength,  // Gradient travels along stroke arc-length (default)
		WorldSpace  // Gradient projects across the shape's bounding box by angle
	};
	FUSION_ENUM_CLASS(EGradientSpace);

    class FUSIONWIDGETS_API FPen final
    {
    public:

		FPen() = default;

		// Implicit ctors
		FPen(const FColor& color, f32 thickness = 1.0f, EPenStyle style = EPenStyle::Solid);
		FPen(const FGradient& gradient, f32 thickness = 1.0f, EPenStyle style = EPenStyle::Solid, const FColor& tint = FColors::White);

		// Named factories
		static FPen Solid(const FColor& color, f32 thickness = 1.0f);
		static FPen Dashed(const FColor& color, f32 thickness = 1.0f, f32 dashLength = 5.0f, f32 dashGap = 5.0f);
		static FPen Dotted(const FColor& color, f32 thickness = 1.0f, f32 dashGap = 5.0f);
		static FPen Gradient(const FGradient& gradient, f32 thickness = 1.0f, const FColor& tint = FColors::White);

		// - Getters -

		const FColor&    GetColor()          const { return m_Color; }
		const FGradient& GetGradient()       const { return m_Gradient.Get(); }
		EPenStyle        GetStyle()          const { return m_Style; }
		f32              GetThickness()      const { return m_Thickness; }
		f32              GetDashLength()     const { return m_DashLength; }
		f32              GetDashGap()        const { return m_DashGap; }
		f32              GetGradientOffset() const { return m_GradientOffset; }
		f32              GetDashPhase()      const { return m_DashPhase; }
		EGradientSpace   GetGradientSpace()  const { return m_GradientSpace; }
		EPenCap          GetCap()            const { return m_Cap; }

		bool HasGradient() const { return GetGradient().IsValid(); }

		bool IsValid() const
		{
			return (HasGradient() || m_Color.a > 0.001f) && m_Thickness > 0.01f;
		}

		bool operator==(const FPen& rhs) const
		{
			return m_Style         == rhs.m_Style
				&& m_Cap           == rhs.m_Cap
				&& m_GradientSpace == rhs.m_GradientSpace
				&& m_Thickness     == rhs.m_Thickness
				&& m_DashLength    == rhs.m_DashLength
				&& m_DashGap       == rhs.m_DashGap
				&& m_GradientOffset== rhs.m_GradientOffset
				&& m_DashPhase     == rhs.m_DashPhase
				&& m_Color         == rhs.m_Color
				&& m_Gradient      == rhs.m_Gradient;
		}

		bool operator!=(const FPen& rhs) const { return !operator==(rhs); }

		// - Fluent setters -

		FPen& Color(const FColor& color)       { m_Color = color;           return *this; }
		FPen& SetGradient(const FGradient& gradient) { m_Gradient = gradient; return *this; } // not Gradient(), which makes a new pen
		FPen& Thickness(f32 thickness)         { m_Thickness = thickness;   return *this; }
		FPen& Style(EPenStyle style)           { m_Style = style;           return *this; }
		FPen& DashLength(f32 length)           { m_DashLength = length;     return *this; }
		FPen& DashGap(f32 gap)                 { m_DashGap = gap;           return *this; }
		FPen& GradientOffset(f32 offset)            { m_GradientOffset = offset;  return *this; }
		FPen& DashPhase(f32 phase)                  { m_DashPhase = phase;        return *this; }
		FPen& GradientSpace(EGradientSpace space)   { m_GradientSpace = space;    return *this; }
		FPen& Cap(EPenCap cap)                      { m_Cap = cap;                return *this; }

		//! @brief What to draw for Dashed and Dotted, and where in that pattern a line starts.
		struct FDashPattern
		{
			f32  Length;
			f32  Gap;
			f32  Offset;	// into the dash or the gap it starts in
			bool StartsInDash;
		};

		FDashPattern GetDashPattern() const;

    private:

		FSharedGradient m_Gradient;
		FColor          m_Color;

		f32 m_Thickness      = 0.0f;
		f32 m_DashLength     = 5.0f;
		f32 m_DashGap        = 5.0f;
		f32 m_GradientOffset = 0.0f;
		f32 m_DashPhase      = 0.0f;

		EPenStyle      m_Style         = EPenStyle::None;
		EPenCap        m_Cap           = EPenCap::Flat;
		EGradientSpace m_GradientSpace = EGradientSpace::ArcLength;
    };

} // namespace Fusion
