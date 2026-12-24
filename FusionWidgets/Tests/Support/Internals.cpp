#include "Internals.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	// Explicit template instantiation may name non-public members, so FWidget needs no friend for tests.
	template<auto Member>
	struct TFlagAccess
	{
		friend void SetFlag(FWidget& widget, EWidgetFlags flag, bool set) { (widget.*Member)(flag, set); }
	};
	void SetFlag(FWidget& widget, EWidgetFlags flag, bool set);
	template struct TFlagAccess<&FWidget::SetWidgetFlag>;

	template<auto Member>
	struct THitBoxAccess
	{
		friend FRect GetHitBox(FWidget& widget) { return widget.*Member; }
	};
	FRect GetHitBox(FWidget& widget);
	template struct THitBoxAccess<&FWidget::m_CachedLayerSpaceAABB>;

	void SetOwnLayer(FWidget& widget, bool on)
	{
		SetFlag(widget, EWidgetFlags::ForcePaintBoundary, on);
		widget.UpdateBoundaryFlags();
	}

	FRect HitBoxOf(FWidget& widget) { return GetHitBox(widget); }
}
