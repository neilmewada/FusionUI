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
	}

	bool FPopup::Open(Ref<FWidget> anchor)
	{
		if (!anchor)
			return false;

		const FRect rect = anchor->GetGlobalTransform().TransformAABB(FRect(FVec2(), anchor->GetLayoutSize()));

		return OpenInternal(anchor->GetParentSurface(), rect);
	}

	bool FPopup::OpenAt(Ref<FSurface> parent, FVec2 surfacePosition)
	{
		return OpenInternal(parent, FRect::FromSize(surfacePosition, FVec2()));
	}

	void FPopup::Close()
	{
		if (Ref<FSurface> surface = GetParentSurface())
		{
			surface->Close();
		}
	}

	bool FPopup::OpenInternal(Ref<FSurface> parent, FRect surfaceAnchor)
	{
		// Already open, or placed inside another widget.
		if (!parent || GetParentWidget())
			return false;

		Ref<FApplicationInstance> app = parent->GetApplication();
		if (!app)
			return false;

		return app->GetPopupManager()->OpenPopup(parent, this, surfaceAnchor).IsValid();
	}

} // namespace Fusion
