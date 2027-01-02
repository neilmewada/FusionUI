#pragma once

namespace Fusion
{

    enum class EGradientType : u8
    {
	    Linear,
    	Radial,
    	Conical
    };
    FUSION_ENUM_CLASS(EGradientType);

	enum class EGradientExtend : u8
	{
		Clamp,
		Repeat,
		Reflect
	};
    FUSION_ENUM_CLASS(EGradientExtend);

    struct FGradientStop
    {
        FColor Color;
        float Position = 0.0f; // 0-1
    };

    struct FUSIONWIDGETS_API FGradient
    {
    public:

        // - Factories -

        static FGradient Linear(f32 angle = 0.0f, f32 startPoint = 0.0f, f32 endPoint = 1.0f);
        static FGradient Radial(FVec2 center, f32 radius);
        static FGradient Conical(FVec2 center, f32 angle);

        //! @brief A soft light: a radial gradient that fades from the color to transparent.
        static FGradient Glow(const FColor& color, FVec2 center = FVec2(0.5f, 0.5f), f32 radius = 0.5f);

        // - Builder -

        FGradient& AddStop(FColor color, f32 position);
        FGradient& SetExtend(EGradientExtend extend);

        // - Getters -

        bool IsValid()   const { return m_Stops.Size() >= 2; }
        bool IsLinear()  const { return m_Type == EGradientType::Linear; }
        bool IsRadial()  const { return m_Type == EGradientType::Radial; }
        bool IsConical() const { return m_Type == EGradientType::Conical; }

        EGradientType   GetType()   const { return m_Type; }
        EGradientExtend GetExtend() const { return m_Extend; }
        const auto&     GetStops()  const { return m_Stops; }
        auto&           GetStops()        { return m_Stops; }

        f32   GetAngle()      const { return m_Angle; }       // Linear + Conical
        f32   GetStartPoint() const { return m_StartPoint; }  // Linear
        f32   GetEndPoint()   const { return m_EndPoint; }    // Linear
        FVec2 GetCenter()     const { return m_Center; }      // Radial + Conical
        f32   GetRadius()     const { return m_Radius; }      // Radial

        bool operator==(const FGradient& rhs) const;
        bool operator!=(const FGradient& rhs) const { return !(*this == rhs); }

        // - Setters -

        void SetType(EGradientType type) { m_Type = type; }
        void SetAngle(f32 angle)         { m_Angle = angle; }
        void SetCenter(FVec2 center)     { m_Center = center; }
        void SetRadius(f32 radius)       { m_Radius = radius; }

    private:

        TArray<FGradientStop, 2> m_Stops;

        f32   m_Angle      = 0.0f;
        f32   m_StartPoint = 0.0f;
        f32   m_EndPoint   = 1.0f;
        FVec2 m_Center     = FVec2(0.5f, 0.5f);
        f32   m_Radius     = 0.5f;

        EGradientType         m_Type = EGradientType::Linear;
        EGradientExtend       m_Extend = EGradientExtend::Clamp;
    };

    //! @brief A gradient that copies share, in the size of a pointer. Nobody can change it, so sharing is safe.
    class FUSIONWIDGETS_API FSharedGradient final
    {
    public:

        FSharedGradient() = default;
        FSharedGradient(const FGradient& gradient);

        //! @brief An empty gradient if none was set.
        const FGradient& Get() const;

        bool operator==(const FSharedGradient& rhs) const;
        bool operator!=(const FSharedGradient& rhs) const { return !(*this == rhs); }

    private:

        struct FData : FIntrusiveBase
        {
            FData(const FGradient& gradient) : Gradient(gradient) {}

            const FGradient Gradient;
        };

        IPtr<FData> m_Data;
    };

} // namespace Fusion
