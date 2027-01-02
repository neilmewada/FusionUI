#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FUSION_DEFINE_HANDLE_TYPE(FRenderTargetHandle, u32);

	struct FUIRenderPass
	{
		FRenderTargetHandle Handle;

		SizeT LayerIndex = 0;
		SizeT DrawCmdStartIndex = 0;
		SizeT DrawCmdCount = 0;
	};

	using FUISplitRangeArray = TStableGrowthArray<FSplitRange,   64>;
	using FUIRenderPassArray = TStableGrowthArray<FUIRenderPass, 32>;

	//! @brief What is the same for everything in a layer. Must match _LayerData in Core.slang.
	struct FUILayerData
	{
		FMat4 Transform;
		f32   Opacity = 1.0f; // includes the opacity of the layers it is in
		f32   Padding[3] = {};
	};

	using FUILayerDataArray = TStableGrowthArray<FUILayerData, 64>;

    class FUSIONRENDERER_API FRenderSnapshot : public FIntrusiveBase
    {
    public:

		FRenderSnapshot() = default;

		FUIVertexArray vertexArray;
		FUISplitRangeArray vertexSplits;

		FUIIndexArray indexArray;
		FUISplitRangeArray indexSplits;

		FUIDrawItemArray drawItemArray;
		FUISplitRangeArray drawItemSplits;

		FUIDrawCmdArray drawCmdArray;
		FUISplitRangeArray drawCmdSplits;

		FUIClipRectArray clipRectArray;
		FUISplitRangeArray clipRectSplits;

		FUIGradientStopArray gradientStopArray;
		FUISplitRangeArray gradientStopSplits;

		//! @brief This array defines the actual order of draw commands.
		FUIRenderPassArray renderPassArray;

		FUIViewData viewData;

		FUILayerDataArray layerDataArray;

    };
    
} // namespace Fusion

