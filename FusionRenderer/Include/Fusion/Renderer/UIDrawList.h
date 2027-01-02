#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    using FUIVertexArray        = TStableGrowthArray<FUIVertex,        1024>;
    using FUIIndexArray         = TStableGrowthArray<FUIIndex,         1024>;
    using FUIDrawItemArray      = TStableGrowthArray<FUIDrawItem,      512>;
    using FUIClipRectArray      = TStableGrowthArray<FUIClipRect,      64>;
    using FUIGradientStopArray  = TStableGrowthArray<FUIGradientStop,  64>;
    using FUIDrawCmdArray       = TStableGrowthArray<FUIDrawCmd,       64>;

    //! @brief What an open line does at one of its ends. Flat by default.
    struct FUILineEnd
    {
        //! @brief Where a longer line goes on, if this is only a part of it. The end then fits the next part, and has no cap.
        const FVec2* JoinsTo = nullptr;

        bool IsRound = false;

        //! @brief The nearest other round end, if any. Where the two would overlap, each one stops halfway, so nothing is drawn twice.
        const FVec2* OtherEnd = nullptr;
    };

	class FUSIONRENDERER_API FUIDrawList final
	{
	public:

        // -  Public API -

        void Clear();
        void Finalize();

        SizeT GetCurrentDrawCmdCount() const { return drawCmdArray.Size(); }

        // Current vertex count — used to compute relative index offsets
        u32 GetCurrentVertexCount() const { return (u32)vertexArray.Size(); }

        FUIDrawCmd& NewDrawCmd();

        FUIDrawCmd& AcquireDrawCmd();

        u32 AddDrawItem(const FUIDrawItem& item);

        //! @param uvXValues One value per point.
        //! @param start, end Only used by open lines.
        void AddPolyLine(const FVec2* points, int numPoints, u32 color, f32 thickness, bool closed, bool antiAliased, u32 drawItemIndex = 0, const f32* uvXValues = nullptr, const FRect* minMaxPos = nullptr,
            const FUILineEnd& start = {}, const FUILineEnd& end = {});

        void AddConvexPolyFilled(const FVec2* points, int numPoints, u32 color, bool antiAliased, u32 drawItemIndex = 0, const FDelegate<FVec2(FVec2 point)>& pointToUV = {});

        //! @brief Fills the space between two lines that don't cross. Point i of both lines makes one column.
        void AddStripFilled(const FVec2* pointsA, const FVec2* pointsB, int numPoints, u32 color, bool antiAliased, u32 drawItemIndex = 0, const FDelegate<FVec2(FVec2 point)>& pointToUV = {});

        void AddQuad(const FRect& rect, FVec2 uvMin, FVec2 uvMax, u32 color, u32 drawItemIndex = 0);

        void AddQuadPoints(FVec2 tl, FVec2 tr, FVec2 br, FVec2 bl, FVec2 uvMin, FVec2 uvMax, u32 color, u32 drawItemIndex = 0);

        void PrimReserve(int vertexCount, int indexCount);

    private:

        //! @brief Corners of a line's end that the cap shares, so that there is no seam. Side A is the one `sideNormal` points to.
        struct FCapCorners
        {
            FUIIndex InnerA, OuterA, InnerB, OuterB;
        };

        //! @param outerRadius Where the soft edge ends. Equal to innerRadius if there is none.
        //! @param direction, otherDirection The ways this end and the other end of the same line face.
        //! @param endsMeet The line ends where it starts.
        void AddRoundCap(const FVec2& center, const FVec2& sideNormal, const FVec2& direction, const FVec2& otherDirection, const FVec2* otherEnd, bool endsMeet, f32 innerRadius, f32 outerRadius,
            const FCapCorners& corners, u32 color, u32 drawItemIndex, const FDelegate<FVec2(FVec2 point)>& pointToUV);

        //! @brief Fades a flat end to transparent over `fadeLength`.
        void AddFlatEnd(const FVec2& center, const FVec2& sideNormal, const FVec2& direction, f32 fadeLength, f32 innerRadius, f32 outerRadius,
            const FCapCorners& corners, u32 color, u32 drawItemIndex, const FDelegate<FVec2(FVec2 point)>& pointToUV);

        //! @brief Copies a line into `shortenedPoints`, without the given lengths at its ends. Together they must be shorter than the line.
        void ShortenLine(const FVec2* points, int numPoints, const f32* uvXValues, f32 length, f32 atStart, f32 atEnd);

    public:

        // - Types & Constants -

        struct FStripColumn
        {
            FVec2 A, B;
            f32 Coverage; // below 1 where the strip is thinner than a pixel
        };

        using FTempPointsArray = TStableGrowthArray<FVec2, 128>;
        static constexpr u32 ColorAlphaMask = 0xff000000;

        // - Data -

        FUIVertexArray vertexArray;
        FUIIndexArray indexArray;
        FUIDrawItemArray drawItemArray;
        FUIClipRectArray clipRectArray;
        FUIGradientStopArray gradientStopArray;
        FUIDrawCmdArray drawCmdArray;

        FTempPointsArray temporaryPoints;
        FTempPointsArray shortenedPoints;
        TStableGrowthArray<FStripColumn, 128> stripColumns;
        TStableGrowthArray<f32, 128> shortenedUVXValues;
        FUIVertex* vertexWritePtr = nullptr;
        FUIIndex* indexWritePtr = nullptr;

        // Start offset of current vertex
        FUIIndex vertexCurrentIdx = 0;

        float fringeScale = 1.0f;

        EUIBlendMode blendMode = EUIBlendMode::Normal;


	};

}
