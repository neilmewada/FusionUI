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
    using FUIMatrixArray	    = TStableGrowthArray<FMat4,            64>;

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
        //! @param pointBefore, pointAfter Where the line comes from and goes on to, if it is part of a longer one. Its ends then fit the next parts instead of being flat.
        void AddPolyLine(const FVec2* points, int numPoints, u32 color, f32 thickness, bool closed, bool antiAliased, u32 drawItemIndex = 0, const f32* uvXValues = nullptr, const FRect* minMaxPos = nullptr,
            const FVec2* pointBefore = nullptr, const FVec2* pointAfter = nullptr);

        void AddConvexPolyFilled(const FVec2* points, int numPoints, u32 color, bool antiAliased, u32 drawItemIndex = 0, const FDelegate<FVec2(FVec2 point)>& pointToUV = {});

        void AddQuad(const FRect& rect, FVec2 uvMin, FVec2 uvMax, u32 color, u32 drawItemIndex = 0);

        void AddQuadPoints(FVec2 tl, FVec2 tr, FVec2 br, FVec2 bl, FVec2 uvMin, FVec2 uvMax, u32 color, u32 drawItemIndex = 0);

        void PrimReserve(int vertexCount, int indexCount);

        // - Types & Constants -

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
        FUIVertex* vertexWritePtr = nullptr;
        FUIIndex* indexWritePtr = nullptr;

        // Start offset of current vertex
        FUIIndex vertexCurrentIdx = 0;

        float fringeScale = 1.0f;

        EUIBlendMode blendMode = EUIBlendMode::Normal;


	};

}
