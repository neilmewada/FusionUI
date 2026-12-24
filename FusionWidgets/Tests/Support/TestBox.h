#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Fusion/Widgets.h"

#include <functional>
#include <string_view>
#include <vector>

namespace Fusion::Tests
{
	//! @brief A coloured box with a fixed place and size, so a scene doesn't depend on a layout widget.
	class TestBox : public FContainerWidget
	{
		FUSION_CLASS(TestBox, FContainerWidget)
	public:

		FColor Color;
		FVec2 Place, Size;
		bool Paints = true;
		bool Outline = false;	// a bar above the box that ignores clips, like a focus outline
		int PaintCount = 0;
		std::function<void()> OnPress, OnPaint;

		void ArrangeContent(FVec2) override
		{
			ArrangeContentBase(Size);

			for (int i = 0; i < GetChildCount(); i++)
			{
				Ref<TestBox> box = CastTo<TestBox>(GetChildAt(i));
				if (!box || box->Excluded())
					continue;

				box->SetLayoutPosition(box->Place);
				box->ArrangeContent(box->Size);
			}
		}

		void Paint(FPainter& painter) override
		{
			PaintCount++;
			if (OnPaint)
				OnPaint();
			if (Paints)
				Fill(painter, FRect::FromSize(FVec2(), GetLayoutSize()));
		}

		void PaintOverContent(FPainter& painter) override
		{
			if (!Outline)
				return;

			painter.SetClipEnabled(false);
			Fill(painter, FRect::FromSize(FVec2(0, -20), FVec2(GetLayoutSize().x, 10)));
			painter.SetClipEnabled(true);
		}

		FEventReply OnMouseButtonDown(FMouseEvent&) override
		{
			if (!OnPress)
				return FEventReply::Unhandled();

			OnPress();
			return FEventReply::Handled();
		}

	private:

		void Fill(FPainter& painter, FRect rect)
		{
			painter.SetAntiAliasing(false);
			painter.SetPen(FPen());
			painter.SetBrush(FBrush(Color));
			painter.FillRect(rect);
		}
	};

	//! @brief Makes a box whose colour comes from its name, so every copy of a scene looks the same. `bounds` is relative to the parent.
	inline Ref<TestBox> MakeBox(const char* name, FRect bounds, std::vector<Ref<TestBox>> children = {})
	{
		const u32 hash = (u32)std::hash<std::string_view>()(name);

		Ref<TestBox> box = NewObject<TestBox>(nullptr);
		box->Name(name);
		box->Color = FColor((hash & 0xFF) / 255.0f, ((hash >> 8) & 0xFF) / 255.0f, ((hash >> 16) & 0xFF) / 255.0f);
		box->Place = FVec2(bounds.left, bounds.top);
		box->Size = bounds.GetSize();
		box->Width(box->Size.x);
		box->Height(box->Size.y);
		for (auto& child : children)
			box->AddChildWidget(child);
		return box;
	}

	inline Ref<TestBox> MakeBox(const char* name, f32 x, f32 y, f32 width, f32 height, std::vector<Ref<TestBox>> children = {})
	{
		return MakeBox(name, FRect::FromSize(FVec2(x, y), FVec2(width, height)), std::move(children));
	}
}
