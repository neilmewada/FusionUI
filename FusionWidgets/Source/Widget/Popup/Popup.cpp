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

		return OpenInternal(anchor->GetParentSurface(), rect);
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
		if (!surface || surface->IsClosing())
			return false;

		// Only a popup's surface has a parent. Being its content rules out an FPopup nested in another popup.
		return surface->GetParentSurface() && surface->GetRootWidget().Get() == GetParentWidget().Get();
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
