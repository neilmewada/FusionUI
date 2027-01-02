#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    enum class ETextWrap : u8
    {
        None,  // single line, no breaking
        Word,  // break at word boundaries
        Char,  // break at any character
    };
    FUSION_ENUM_CLASS(ETextWrap);

    class FUSIONWIDGETS_API FPainter
    {
    public:

        FPainter(FLayer* layer);

        FPainter(const FPainter&) = delete;
        FPainter& operator=(const FPainter&) = delete;

        // - Public API -

        void ResetState();

        FLayer* GetLayer() const { return m_Layer; }

        f32 GetCurrentOpacity() const { return m_OpacityStack.IsEmpty() ? 1.0f : m_OpacityStack.Last(); }

        void SetAntiAliasing(bool enabled) { m_AntiAliased = enabled; }

        void PushTransform(const FAffineTransform& transform);
        void PopTransform();

        FAffineTransform GetCurrentTransform();

        void SetFont(const FFont& font) { m_CurrentFont = font; }
        void SetPen(const FPen& pen) { m_CurrentPen = pen; }
        void SetBrush(const FBrush& brush) { m_CurrentBrush = brush; }

        // - Path API -

        void PathClear();

        void PathInsert(FVec2 point);
        void PathArcTo(const FVec2& center, float radius, float startAngleRadians, float endAngleRadians);
        void PathArcToFast(const FVec2& center, float radius, float startAngleRadians, float endAngleRadians);

        void PathBezierCubicCurveTo(const FVec2& p1, const FVec2& p2, const FVec2& p3, const FVec2& p4, int numSegments = 0);
        void PathQuadraticCubicCurveTo(const FVec2& p1, const FVec2& p2, const FVec2& p3, int numSegments = 0);

        void PathRect(FRect rect, FVec4 cornerRadius = FVec4());
        void PathCircle(const FVec2& center, f32 radius);

        bool PathFill();
        bool PathStroke(bool closed);
        bool PathFillAndStroke();

        // - Simple Shapes -

        void StrokeRect(const FRect& rect, const FVec4& cornerRadius = FVec4());
        void FillRect(const FRect& rect, const FVec4& cornerRadius = FVec4());
        void FillAndStrokeRect(const FRect& rect, const FVec4& cornerRadius = FVec4());

        void StrokeCircle(const FVec2& center, f32 radius);
        void FillCircle(const FVec2& center, f32 radius);
        void FillAndStrokeCircle(const FVec2& center, f32 radius);

        void DrawLine(const FVec2& p1, const FVec2& p2);

        //! @brief Fills the space between two lines with the brush, such as a stacked area or a min/max band. They may cross.
        //! Both need the same number of points, going left to right, and each pair of points the same x.
        void FillBetween(const TArray<FVec2>& pointsA, const TArray<FVec2>& pointsB);

        //! @brief Fills the space between a line and a flat baseline, which may be below, above or in the middle of it.
        //! The points have to go left to right.
        void FillBetween(const TArray<FVec2>& points, f32 baselineY);

        void StrokeShape(const FRect& rect, const FShape& shape);
        void FillShape(const FRect& rect, const FShape& shape);
        void FillAndStrokeShape(const FRect& rect, const FShape& shape);

        // - Clipping -

        bool IsRectClipped(const FRect& localRect, f32 margin = 0.0f);

        void SetClipEnabled(bool enabled) { m_ClipEnabled = enabled; }
        void PushClip(const FRect& rect, const FShape& shape);
        void PopClip();

        //! @brief The clip that content is currently inside, even while clipping is disabled.
        int GetInnermostClipIndex() const { return m_ClipStack.IsEmpty() ? kClipIndexInherit : m_ClipStack.Last(); }

        // - Text -

        void DrawText(const FVec2& pos, const FString& text);

        void DrawText(const FRect& rect, const FString& text,
                      ETextWrap wrap   = ETextWrap::None,
                      EHAlign   hAlign = EHAlign::Left,
                      EVAlign   vAlign = EVAlign::Top);

    private:

        int CalculateNumCircleSegments(float radius) const;

        int GetCurrentClipIndex() const
        {
            return m_ClipEnabled ? GetInnermostClipIndex() : kClipIndexNone;
        }

        // - Draw Items -

        FUIDrawItem MakeDrawItem(EUIShaderType shaderType) const;
        FUIDrawItem MakeTextItem() const;
        FUIDrawItem MakeGradientItem(const FGradient& gradient, FVec2 rectSize);
        //! @brief For the current brush's image. False if the image isn't in the atlas.
        bool MakeImageItem(FUIDrawItem& item, FVec2 rectSize) const;
        //! @brief For the current brush. False if it has nothing to draw.
        bool MakeBrushItem(FUIDrawItem& item, FVec2 rectSize);
        void AddGradientStops(FUIDrawItem& item, const FGradient& gradient);

        // - Path Internals -

        void PathMinMax(FVec2 point, FVec2 localPoint);
        void PathArcTo(const FVec2& center, float radius, float startAngleRadians, float endAngleRadians, int numSegments);
        void PathArcToFastInternal(const FVec2& center, float radius, int sampleMin, int sampleMax, int step);

        bool PathStrokeInternal(bool closed);
        void StrokeDashes(bool closed, u32 color, u32 drawItemIndex, bool isGradientArcLength, const FRect* gradientRect);
        bool PathFillInternal();

        //! @param pointsB Null for a flat line at `baselineY`.
        void FillBetweenInternal(const FVec2* pointsA, const FVec2* pointsB, f32 baselineY, int numPoints);

        using FPathArray = TStableGrowthArray<FVec2, 128>;
        using FFloatArray = TStableGrowthArray<f32, 128>;
        using FOpacityStack = TStableGrowthArray<f32, 32>;
        using FTransformStack = TStableGrowthArray<FAffineTransform, 128>;
        using FClipStack = TStableGrowthArray<int, 32>;

        static constexpr u32 kArcFastTableSize = 48;

        FLayer* m_Layer = nullptr;
        FSurface* m_Surface = nullptr;
        FApplicationInstance* m_Application = nullptr;
        FUIDrawList* m_DrawList = nullptr;

        FFont  m_CurrentFont;
        FPen   m_CurrentPen;
        FBrush m_CurrentBrush;

        FPathArray m_Path;
        FVec2 m_PathMin, m_PathMax;
        FVec2 m_LocalPathMin, m_LocalPathMax;

        FFloatArray m_TempPoints;
        FPathArray m_DashPoints;
        FPathArray m_FillPointsA, m_FillPointsB;
        FFloatArray m_DashGradientPositions;
        TStableGrowthArray<int, 32> m_DashStarts;

        FOpacityStack m_OpacityStack;
        FTransformStack m_TransformStack;
        FClipStack m_ClipStack;
        bool m_ClipEnabled = true;

        f32 m_DpiScale = 1.0f;

        f32 m_CircleSegmentMaxError = 0.2f;
        f32 m_CurveTessellationTolerance = 1.25f;

        FVec2 m_ArcFastVertex[kArcFastTableSize] = {};
        float m_ArcFastRadiusCutoff = 0;
        bool m_AntiAliased = true;
    };

} // namespace Fusion
