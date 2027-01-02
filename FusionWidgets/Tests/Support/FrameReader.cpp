#include "FrameReader.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <format>

namespace Fusion::Tests
{
	static constexpr f32 kEdgeTolerance = 0.001f;
	static constexpr f32 kColorStep = 1.0f / 255.0f;

	static bool Near(f32 a, f32 b, f32 tolerance) { return std::abs(a - b) <= tolerance; }

	static FVec4 Unpack(u32 color)
	{
		return FVec4(f32(color & 0xFF), f32((color >> 8) & 0xFF), f32((color >> 16) & 0xFF), f32(color >> 24)) * kColorStep;
	}

	static FVec2 Transform(const FMat4& matrix, FVec2 point)
	{
		const FVec4 result = matrix * FVec4(point.x, point.y, 0, 1);
		return FVec2(result.x, result.y);
	}

	// Twice the signed area of the triangle a, b, c.
	static f32 Cross(FVec2 a, FVec2 b, FVec2 c)
	{
		return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
	}

	bool FCover::Matches(const FCover& other) const
	{
		if (Shader != other.Shader || Blend != other.Blend || Flags != other.Flags || TextureIndex != other.TextureIndex)
			return false;

		if (!Near(Color.x, other.Color.x, kColorStep) || !Near(Color.y, other.Color.y, kColorStep) ||
			!Near(Color.z, other.Color.z, kColorStep) || !Near(Color.w, other.Color.w, kColorStep))
			return false;

		if (!Near(ClipAlpha, other.ClipAlpha, 0.02f))
			return false;

		if (!Near(UV.x, other.UV.x, 0.0005f) || !Near(UV.y, other.UV.y, 0.0005f))
			return false;

		return std::ranges::equal(Data, other.Data, [](f32 a, f32 b) { return Near(a, b, 0.001f); }) &&
			std::ranges::equal(Stops, other.Stops, [](const FUIGradientStop& a, const FUIGradientStop& b)
			{
				return a.packedColor == b.packedColor && Near(a.position, b.position, 0.001f);
			});
	}

	std::string FCover::ToString() const
	{
		static constexpr const char* kNames[] = { "SolidColor", "Texture", "LinearGradient", "RadialGradient", "ConicGradient", "SDFText", "Custom" };
		std::string text = std::format("{} ({:.2f}, {:.2f}, {:.2f}, {:.2f})", kNames[(u32)Shader], Color.x, Color.y, Color.z, Color.w);
		if (Shader != EUIShaderType::SolidColor)
			text += std::format(" at uv ({:.4f}, {:.4f})", UV.x, UV.y);
		return text;
	}

	FFrameReader::FFrameReader(IPtr<FRenderSnapshot> frame) : m_Frame(frame)
	{
		if (!m_Frame)
			return;

		for (SizeT i = 0; i < m_Frame->layerDataArray.Size(); i++)
			m_WindowToLayer.push_back(m_Frame->layerDataArray[i].Transform.GetInverse());

		for (SizeT passIndex = 0; passIndex < m_Frame->renderPassArray.Size(); passIndex++)
		{
			const FUIRenderPass& pass = m_Frame->renderPassArray[passIndex];
			const FMat4 layerToWindow = m_Frame->layerDataArray[pass.LayerIndex].Transform;

			for (SizeT cmdIndex = pass.DrawCmdStartIndex; cmdIndex < pass.DrawCmdStartIndex + pass.DrawCmdCount; cmdIndex++)
			{
				const FUIDrawCmd& cmd = m_Frame->drawCmdArray[cmdIndex];
				const SizeT vertexBase = m_Frame->vertexSplits[pass.LayerIndex].StartOffset / sizeof(FUIVertex) + cmd.VertexOffset;
				const SizeT indexBase = m_Frame->indexSplits[pass.LayerIndex].StartOffset / sizeof(FUIIndex) + cmd.IndexOffset;

				const SizeT layerIndexCount = m_Frame->indexSplits[pass.LayerIndex].ByteSize / sizeof(FUIIndex);
				if (cmd.IndexOffset + cmd.IndexCount > layerIndexCount)
				{
					ADD_FAILURE() << "A draw command in layer " << pass.LayerIndex << " reads indices " << cmd.IndexOffset << " to "
						<< cmd.IndexOffset + cmd.IndexCount << ", but the layer only has " << layerIndexCount;
					continue;
				}

				for (u32 i = 0; i + 2 < cmd.IndexCount; i += 3)
				{
					FTriangle triangle{ .Layer = (u32)pass.LayerIndex, .DrawCmd = cmdIndex };
					for (int k = 0; k < 3; k++)
					{
						triangle.Vertices[k] = u32(vertexBase + m_Frame->indexArray[indexBase + i + k]);
						triangle.Corners[k] = Transform(layerToWindow, m_Frame->vertexArray[triangle.Vertices[k]].pos);
					}
					triangle.DrawItem = m_Frame->vertexArray[triangle.Vertices[0]].drawItemIndex;

					const FVec2 (&c)[3] = triangle.Corners;
					if (std::abs(Cross(c[0], c[1], c[2])) < 1e-6f)
						continue;

					triangle.Bounds = FRect(
						std::min({ c[0].x, c[1].x, c[2].x }) - kEdgeTolerance, std::min({ c[0].y, c[1].y, c[2].y }) - kEdgeTolerance,
						std::max({ c[0].x, c[1].x, c[2].x }) + kEdgeTolerance, std::max({ c[0].y, c[1].y, c[2].y }) + kEdgeTolerance);
					m_Triangles.push_back(triangle);
				}
			}
		}
	}

	f32 FFrameReader::ClipAlphaAt(const FTriangle& triangle, FVec2 point) const
	{
		// Must follow the clip rules in Core.slang.
		const FSplitRange& items = m_Frame->drawItemSplits[triangle.Layer];
		const FSplitRange& clips = m_Frame->clipRectSplits[triangle.Layer];
		const FVec2 layerPoint = Transform(m_WindowToLayer[triangle.Layer], point);

		f32 alpha = 1.0f;
		int index = m_Frame->drawItemArray[items.StartOffset / sizeof(FUIDrawItem) + triangle.DrawItem].clipRectIndex;

		for (int depth = 0; depth < kMaxClipDepth && index >= 0; depth++)
		{
			if ((SizeT)index >= clips.ByteSize / sizeof(FUIClipRect))
			{
				ADD_FAILURE() << "Clip " << index << " is outside layer " << triangle.Layer << "'s clips";
				return 0.0f;
			}

			const FUIClipRect& clip = m_Frame->clipRectArray[clips.StartOffset / sizeof(FUIClipRect) + index];
			const FVec2 p = Transform(clip.clipInverseTransform, layerPoint);
			const f32 radius = p.x > 0
				? (p.y > 0 ? clip.cornerRadii.z : clip.cornerRadii.y)
				: (p.y > 0 ? clip.cornerRadii.w : clip.cornerRadii.x);
			const f32 x = std::abs(p.x) - clip.clipHalfSize.x + radius;
			const f32 y = std::abs(p.y) - clip.clipHalfSize.y + radius;
			const f32 distance = std::hypot(std::max(x, 0.0f), std::max(y, 0.0f)) + std::min(std::max(x, y), 0.0f) - radius;

			alpha *= std::clamp(0.5f - distance, 0.0f, 1.0f);
			index = clip.parentClipIndex;
		}
		return alpha;
	}

	std::vector<FCover> FFrameReader::CoversAt(FVec2 point) const
	{
		std::vector<FCover> covers;
		std::vector<const FTriangle*> sameShape;	// the triangles behind the last cover

		for (const FTriangle& triangle : m_Triangles)
		{
			const FRect& bounds = triangle.Bounds;
			if (point.x < bounds.left || point.x > bounds.right || point.y < bounds.top || point.y > bounds.bottom)
				continue;

			const FVec2 (&c)[3] = triangle.Corners;
			const f32 area = Cross(c[0], c[1], c[2]);
			f32 weights[3];
			bool inside = true;
			for (int k = 0; k < 3 && inside; k++)
			{
				const FVec2 a = c[(k + 1) % 3], b = c[(k + 2) % 3];
				const f32 cross = Cross(a, b, point);
				weights[k] = cross / area;
				inside = cross * (area > 0 ? 1.0f : -1.0f) >= -kEdgeTolerance * std::hypot(b.x - a.x, b.y - a.y);
			}
			if (!inside)
				continue;

			// A point on the edge between two triangles of one shape is still only drawn once.
			auto sharesAnEdge = [&](const FTriangle* other)
			{
				if (other->DrawCmd != triangle.DrawCmd || other->DrawItem != triangle.DrawItem)
					return false;
				int shared = 0;
				for (u32 vertex : triangle.Vertices)
					shared += (int)std::ranges::count(other->Vertices, vertex);
				return shared >= 2;
			};
			if (std::ranges::any_of(sameShape, sharesAnEdge))
			{
				sameShape.push_back(&triangle);
				continue;
			}

			FCover cover;
			for (int k = 0; k < 3; k++)
			{
				const FUIVertex& vertex = m_Frame->vertexArray[triangle.Vertices[k]];
				cover.Color = cover.Color + Unpack(vertex.color) * weights[k];
				cover.UV = cover.UV + vertex.uv * weights[k];
			}

			cover.Color.w *= m_Frame->layerDataArray[triangle.Layer].Opacity;
			cover.ClipAlpha = ClipAlphaAt(triangle, point);
			if (cover.ClipAlpha <= 0.5f || cover.Color.w < 0.5f * kColorStep)
				continue;

			const SizeT itemBase = m_Frame->drawItemSplits[triangle.Layer].StartOffset / sizeof(FUIDrawItem);
			const SizeT stopBase = m_Frame->gradientStopSplits[triangle.Layer].StartOffset / sizeof(FUIGradientStop);
			const FUIDrawItem& item = m_Frame->drawItemArray[itemBase + triangle.DrawItem];

			// The item's numbers start here, after its indices and flags.
			constexpr SizeT kFirstValue = offsetof(FUIDrawItem, imageUVMin);
			static_assert(kFirstValue + sizeof(cover.Data) == sizeof(FUIDrawItem));

			cover.Shader = item.shaderType;
			cover.Blend = m_Frame->drawCmdArray[triangle.DrawCmd].BlendMode;
			cover.Flags = item.drawItemFlags;
			cover.TextureIndex = item.textureIndex;
			std::memcpy(cover.Data.data(), (const u8*)&item + kFirstValue, sizeof(cover.Data));
			for (int i = 0; i < item.gradientStopCount; i++)
				cover.Stops.push_back(m_Frame->gradientStopArray[stopBase + item.gradientStartIndex + i]);

			covers.push_back(std::move(cover));
			sameShape = { &triangle };
		}
		return covers;
	}

	std::optional<FColor> FFrameReader::ColorAt(FVec2 point, std::string& whyNot) const
	{
		FVec4 result;
		for (const FCover& cover : CoversAt(point))
		{
			if (cover.Shader != EUIShaderType::SolidColor || cover.Blend != EUIBlendMode::Normal)
			{
				whyNot = "covered by " + cover.ToString();
				return std::nullopt;
			}

			const f32 alpha = cover.Color.w * cover.ClipAlpha;
			const f32 below = result.w * (1.0f - alpha);
			const f32 total = alpha + below;
			result = FVec4(
				(cover.Color.x * alpha + result.x * below) / total,
				(cover.Color.y * alpha + result.y * below) / total,
				(cover.Color.z * alpha + result.z * below) / total,
				total);
		}
		return FColor(result.x, result.y, result.z, result.w);
	}

	::testing::AssertionResult SameColor(const FColor& actual, const FColor& expected)
	{
		const f32 tolerance = 1.5f * kColorStep;
		if (Near(actual.r, expected.r, tolerance) && Near(actual.g, expected.g, tolerance) &&
			Near(actual.b, expected.b, tolerance) && Near(actual.a, expected.a, tolerance))
			return ::testing::AssertionSuccess();

		auto text = [](const FColor& c) { return std::format("({:.3f}, {:.3f}, {:.3f}, {:.3f})", c.r, c.g, c.b, c.a); };
		return ::testing::AssertionFailure() << "got " << text(actual) << ", expected " << text(expected);
	}
}
