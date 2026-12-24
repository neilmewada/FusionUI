#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Fusion/Widgets.h"

#include <functional>
#include <source_location>
#include <stdexcept>
#include <string>
#include <vector>

namespace Fusion::Tests
{
	//! @brief One version of a scene. Finds widgets by their Name, because every version has its own copies.
	class Scene
	{
	public:

		explicit Scene(Ref<FWidget> root) : m_Root(root) {}

		//! @brief Throws if no widget has this name, or more than one does.
		FWidget& operator[](const char* name);

		template<class TWidget>
		TWidget& Get(const char* name)
		{
			TWidget* widget = dynamic_cast<TWidget*>(&(*this)[name]);
			if (!widget)
				throw std::runtime_error(std::string("\"") + name + "\" is a different kind of widget");
			return *widget;
		}

	private:

		Ref<FWidget> m_Root;
	};

	//! @brief Builds a new copy of a scene. Must give the same result every time.
	using FBuild = std::function<Ref<FWidget>()>;

	//! @brief Sets properties, or adds, removes and reorders widgets. Can't use the mouse or keyboard, because it also runs before the first frame.
	using FChange = std::function<void(Scene&)>;

	//! @brief To leave out a check, set it to the reason why a difference is correct.
	struct FCompareOptions
	{
		const char* SkipLayers = nullptr;
		const char* SkipHistory = nullptr;
	};

	//! @brief Compares layout, clicks and drawing between versions of a scene that should be identical, at the start and after each change.
	//! Versions differ in which widgets have their own layer, and in whether the changes came before or after the first frame.
	std::vector<std::string> FindDifferences(const FBuild& build, const std::vector<FChange>& changes = {}, FCompareOptions options = {});

	//! @brief Fails the test for each difference found.
	void CheckConsistent(const FBuild& build, const std::vector<FChange>& changes = {}, FCompareOptions options = {},
		std::source_location where = std::source_location::current());
}
