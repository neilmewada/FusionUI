#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FPopup::FPopup()
	{
		m_BlocksBackground = true;
		m_AcceptsKeyboard = false;
		m_Policy = EPopupPolicy::Auto;
		m_Placement = EPopupPlacement::Below;
	}

	bool FPopup::Open(Ref<FWidget> anchor)
	{
		if (!anchor)
			return false;

		const FRect rect = anchor->GetGlobalTransform().TransformAABB(FRect(FVec2(), anchor->GetLayoutSize()));

		if (!OpenInternal(anchor->GetParentSurface(), rect))
			return false;

		m_Anchor = anchor;
		return true;
	}

	bool FPopup::OpenAt(Ref<FSurface> parent, FVec2 surfacePosition)
	{
		return OpenInternal(parent, FRect::FromSize(surfacePosition, FVec2()));
	}

	void FPopup::Close()
	{
		if (IsOpen())
			GetParentSurface()->Close();
	}

	bool FPopup::IsOpen() const
	{
		Ref<FSurface> surface = GetParentSurface();
		return m_IsOpened && surface && !surface->IsClosing();
	}

	bool FPopup::OpenInternal(Ref<FSurface> parent, FRect surfaceAnchor)
	{
		// Already open, or placed inside another widget.
		if (!parent || GetParentWidget())
			return false;

		Ref<FApplicationInstance> app = parent->GetApplication();
		if (!app)
			return false;

		m_Anchor = nullptr;
		m_IsOpened = app->GetPopupManager()->OpenPopup(parent, this, surfaceAnchor).IsValid();

		return m_IsOpened;
	}

	void FPopup::SetParentSurfaceRecursive(Ref<FSurface> surface)
	{
		Super::SetParentSurfaceRecursive(surface);

		if (surface || !m_IsOpened)
			return;

		m_IsOpened = false;
		m_OnClosed.Broadcast(this);
	}

} // namespace Fusion
