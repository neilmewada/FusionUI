#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Fusion/Widgets.h"

namespace Fusion::Tests
{
	//! @brief Gives any widget its own layer, or takes it away. ForcePaintBoundary() only exists on some widget classes.
	void SetOwnLayer(FWidget& widget, bool on);

	//! @brief The box that clicks are checked against before looking inside a widget.
	FRect HitBoxOf(FWidget& widget);
}
