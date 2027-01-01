#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FLayer::FLayer(FName name) : Super(name)
	{
		
	}

	Ref<FSurface> FLayer::GetWidgetSurface()
	{
		if (Ref<FWidget> widget = GetOwningWidget())
		{
			return widget->GetParentSurface();
		}

		return nullptr;
	}

	f32 FLayer::GetDpiScale()
	{
		if (Ref<FWidget> widget = m_OwningWidget.Lock())
		{
			if (Ref<FSurface> surface = widget->GetParentSurface())
			{
				return surface->GetDpiScale();
			}
		}
		
		return 1.0f;
	}

	bool FLayer::NeedsRepaint()
	{
		if (Ref<FWidget> widget = m_OwningWidget.Lock())
		{
			return widget->IsPaintDirty();
		}
		return false;
	}

	void FLayer::DoPaintIfNeeded()
	{
		if (NeedsRepaint())
		{
			DoPaint();
		}
		else
		{
			for (auto layer : m_Children)
			{
				layer->DoPaintIfNeeded();
			}
		}
	}

	FAffineTransform FLayer::GetGlobalTransform()
	{
		FAffineTransform global = GetTransformInParentSpace();

		Ref<FLayer> parent = m_Parent.Lock();

		while (parent != nullptr)
		{
			global = parent->GetTransformInParentSpace() * global;

			parent = parent->m_Parent.Lock();
		}

		return global;
	}

	void FLayer::DoPaint()
	{
		if (Ref<FWidget> widget = GetOwningWidget())
		{
			FPainter painter{ this };

			m_DrawList.Clear();
			m_SplitPoints.Clear();

			// Default draw item always exists
			m_DrawList.drawItemArray[0].clipRectIndex = kClipIndexInherit;

			DoPaint(widget, painter);

			m_DrawList.Finalize();

			GrowAncestorHitBoxes();

			if (Ref<FSurface> surface = widget->GetParentSurface())
				surface->MarkCompositeNeeded();
		}
	}

	void FLayer::GrowAncestorHitBoxes()
	{
		Ref<FWidget> child = GetOwningWidget();
		if (!child)
			return;

		FRect box = child->m_CachedLayerSpaceAABB;

		while (Ref<FWidget> parent = child->GetParentWidget())
		{
			// Children outside a clip can't be seen or clicked.
			if (parent->IsClipContent())
				break;

			// A paint boundary's box is in its own layer's space.
			if (child->IsPaintBoundary())
				box = parent->m_CachedLayerSpaceTransform.TransformAABB(box);

			const FRect grown = FRect::Union(parent->m_CachedLayerSpaceAABB, box);

			// If it fits here, it already fits in everything above.
			if (grown == parent->m_CachedLayerSpaceAABB)
				break;

			parent->m_CachedLayerSpaceAABB = grown;
			child = parent;
		}
	}

	void FLayer::DoPaint(Ref<FWidget> widget, FPainter& painter)
	{
		if (widget == nullptr || widget->IsFaulted() || widget->Excluded() || !widget->Visible())
			return;

		// If a widget in the children hierarchy is a paint boundary
		if (widget != GetOwningWidget().Get() && widget->IsPaintBoundary())
		{
			if (Ref<FLayerTree> tree = m_OwnerTree.Lock())
			{
				if (Ref<FLayer> layer = tree->FindLayerForWidget(widget->GetUuid()))
				{
					// NewDrawCmd() reuses an empty command, so take the index after calling it.
					m_DrawList.NewDrawCmd();
					m_SplitPoints.Add({
						.DrawCmdIndex = m_DrawList.GetCurrentDrawCmdCount() - 1,
						.ChildLayer = layer,
						.ClipIndex = painter.GetInnermostClipIndex()
					});

					layer->m_CachedTransformInParentLayerSpace = painter.GetCurrentTransform();

					layer->DoPaintIfNeeded();
				}
			}

			return;
		}

		FVec2 pivot = widget->Pivot() * widget->GetLayoutSize();

		painter.PushTransform(
			FAffineTransform::Translation(widget->GetLayoutPosition()) *
			FAffineTransform::Translation(pivot) *
			widget->Transform() *
			FAffineTransform::Translation(-pivot)
		);

		widget->m_CachedLayerSpaceTransform = painter.GetCurrentTransform();

		// Own AABB: transform the [0,0 → layoutSize] rect into layer space
		widget->m_CachedLayerSpaceAABB = widget->m_CachedLayerSpaceTransform.TransformAABB(
			FRect(FVec2(0, 0), widget->GetLayoutSize())
		);

		painter.ResetState();

		widget->SetWidgetFlag(EWidgetFlags::PaintDirty, false);
		widget->Paint(painter);

		bool clipPushed = false;

		if (widget->IsClipContent())
		{
			painter.PushClip(FRect(FVec2(), widget->GetLayoutSize()), widget->GetClipShape());
			clipPushed = true;
		}

		for (int i = 0; i < widget->GetChildCount(); i++)
		{
			if (Ref<FWidget> child = widget->GetChildAt(i))
			{
				DoPaint(child.Get(), painter);

				// We only include children in AABB if clipping is disabled
				if (widget->IsClipContent())
					continue;

				// painter.GetCurrentTransform() is always the parent widget's transform here,
				// whether child was paint boundary (no push/pop) or normal (pushed then popped).
				if (child->IsPaintBoundary())
				{
					// child->cachedLayerSpaceAABB is in child layer space; convert to this layer
					widget->m_CachedLayerSpaceAABB = FRect::Union(
						widget->m_CachedLayerSpaceAABB,
						painter.GetCurrentTransform().TransformAABB(child->m_CachedLayerSpaceAABB)
					);
				}
				else
				{
					widget->m_CachedLayerSpaceAABB = FRect::Union(
						widget->m_CachedLayerSpaceAABB,
						child->m_CachedLayerSpaceAABB
					);
				}
			}
		}

		if (clipPushed)
		{
			painter.PopClip();
		}

		painter.ResetState();

		widget->PaintOverContent(painter);

		painter.PopTransform();
	}
} // namespace Fusion
