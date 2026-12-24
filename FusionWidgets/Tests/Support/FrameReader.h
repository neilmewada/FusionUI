#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "Fusion/Widgets.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Fusion::Tests
{
	//! @brief One thing drawn over a point.
	struct FCover
	{
		EUIShaderType Shader = EUIShaderType::SolidColor;
		EUIBlendMode Blend = EUIBlendMode::Normal;
		EUIDrawItemFlags Flags = EUIDrawItemFlags::None;
		u32 TextureIndex = 0;
		FVec4 Color;
		FVec2 UV;
		f32 ClipAlpha = 1.0f;
		std::array<f32, 32> Data{};
		std::vector<FUIGradientStop> Stops;

		bool Matches(const FCover& other) const;
		std::string ToString() const;
	};

	//! @brief Works out what a frame draws at a point, without a GPU.
	class FFrameReader
	{
	public:

		explicit FFrameReader(IPtr<FRenderSnapshot> frame);

		//! @brief Everything visible at a point, from back to front.
		std::vector<FCover> CoversAt(FVec2 point) const;

		//! @brief The blended colour at a point. Null if something there can't be worked out, such as text; `whyNot` says what.
		std::optional<FColor> ColorAt(FVec2 point, std::string& whyNot) const;

	private:

		struct FTriangle
		{
			FVec2 Corners[3];
			FRect Bounds;
			u32 Vertices[3];
			u32 Layer;
			u32 DrawItem;
			SizeT DrawCmd;
		};

		f32 ClipAlphaAt(const FTriangle& triangle, FVec2 point) const;

		IPtr<FRenderSnapshot> m_Frame;
		std::vector<FMat4> m_WindowToLayer;
		std::vector<FTriangle> m_Triangles;
	};

	//! @brief Equal to within one 8-bit step, because vertex colours are rounded down.
	::testing::AssertionResult SameColor(const FColor& actual, const FColor& expected);
}
