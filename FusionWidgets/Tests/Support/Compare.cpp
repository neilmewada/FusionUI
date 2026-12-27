#include "Compare.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Internals.h"
#include "WidgetTest.h"

#include <cmath>
#include <format>
#include <map>

namespace Fusion::Tests
{
	static constexpr FVec2i kWindowSize = { 800, 600 };

	// Off whole numbers, so points don't land exactly on the edges of widgets.
	static constexpr f32 kGridStart = 3.3f;
	static constexpr f32 kGridStep = 7.0f;

	static void Visit(Ref<FWidget> widget, const std::string& path, const std::function<void(Ref<FWidget>, const std::string&)>& visit)
	{
		if (!widget)
			return;

		visit(widget, path);
		for (int i = 0; i < widget->GetChildCount(); i++)
			Visit(widget->GetChildAt(i), path + "/" + std::to_string(i), visit);
	}

	static bool HasName(FWidget& widget)
	{
		// Every widget is called "Widget" until it's given a name.
		const FString name = widget.GetName().ToString();
		return !name.IsEmpty() && name != FString("Widget");
	}

	static std::string NameOf(FWidget& widget, const std::string& path)
	{
		const FString name = widget.GetName().ToString();
		return !HasName(widget) ? std::string(widget.GetClassName().ToString().CStr()) + " " + path : std::string(name.CStr());
	}

	FWidget& Scene::operator[](const char* name)
	{
		FWidget* found = nullptr;
		int count = 0;
		std::string names;

		Visit(m_Root, "root", [&](Ref<FWidget> widget, const std::string&)
		{
			if (!HasName(*widget))
				return;

			const FString widgetName = widget->GetName().ToString();
			names += std::string(names.empty() ? "" : ", ") + widgetName.CStr();
			if (widgetName == FString(name))
			{
				found = widget.Get();
				count++;
			}
		});

		if (count == 0)
			throw std::runtime_error(std::format("no widget is called \"{}\". The names are: {}", name, names));
		if (count > 1)
			throw std::runtime_error(std::format("more than one widget is called \"{}\"", name));
		return *found;
	}

	namespace
	{
		struct FNode
		{
			std::string Path, Name;
			FName Class;
			FVec2 Position, Size;
		};

		struct FVersion
		{
			std::string Label;
			Ref<FWidget> Root;
			Ref<FNativeSurface> Surface;
			FWindowHandle Window;
			std::function<void(size_t step)> SetLayers = [](size_t) {};
		};

		// What one version looks like in the current frame.
		struct FResult
		{
			std::vector<FNode> Nodes;
			std::map<FWidget*, int> NodeByWidget;
			std::vector<int> Hits;	// a node per grid point, or -1
			std::vector<std::vector<FCover>> Covers;
		};
	}

	static std::vector<FVec2> GridPoints()
	{
		std::vector<FVec2> points;
		for (f32 y = kGridStart; y < kWindowSize.y; y += kGridStep)
			for (f32 x = kGridStart; x < kWindowSize.x; x += kGridStep)
				points.push_back(FVec2(x, y));
		return points;
	}

	static FVersion OpenVersion(FTestApp& app, const FBuild& build, std::string label)
	{
		FVersion version{ .Label = std::move(label), .Root = build() };
		version.Surface = app.Open(version.Root, kWindowSize);
		version.Window = app.Window;
		return version;
	}

	static void AddNodes(Ref<FWidget> widget, const std::string& path, FResult& result)
	{
		// A hidden widget keeps the layout it had when it was last shown.
		if (!widget || widget->Excluded())
			return;

		result.NodeByWidget[widget.Get()] = (int)result.Nodes.size();
		result.Nodes.push_back({ path, NameOf(*widget, path), widget->GetClassName(), widget->GetLayoutPosition(), widget->GetLayoutSize() });

		for (int i = 0; i < widget->GetChildCount(); i++)
			AddNodes(widget->GetChildAt(i), path + "/" + std::to_string(i), result);
	}

	static FResult Capture(FTestApp& app, const FVersion& version, const std::vector<FVec2>& grid)
	{
		FResult result;
		AddNodes(version.Root, "root", result);

		const FFrameReader reader(app.Renderer.LastFrame(version.Window));
		for (FVec2 point : grid)
		{
			auto hit = result.NodeByWidget.find(version.Surface->HitTestWidget(point));
			result.Hits.push_back(hit != result.NodeByWidget.end() ? hit->second : -1);
			result.Covers.push_back(reader.CoversAt(point));
		}
		return result;
	}

	static bool SamePlace(const FNode& a, const FNode& b)
	{
		auto near = [](FVec2 p, FVec2 q) { return std::abs(p.x - q.x) <= 0.01f && std::abs(p.y - q.y) <= 0.01f; };
		return near(a.Position, b.Position) && near(a.Size, b.Size);
	}

	static std::string DescribeCovers(const std::vector<FCover>& covers)
	{
		std::string text;
		for (const FCover& cover : covers)
			text += (text.empty() ? "" : " + ") + cover.ToString();
		return text.empty() ? "nothing" : text;
	}

	static void Compare(const FResult& expected, const FResult& actual, const std::vector<FVec2>& grid, const std::string& where, std::vector<std::string>& lines)
	{
		// - Layout -

		const size_t nodeCount = std::max(expected.Nodes.size(), actual.Nodes.size());
		int moved = 0;
		std::string first;
		for (size_t i = 0; i < nodeCount; i++)
		{
			if (i >= expected.Nodes.size() || i >= actual.Nodes.size() ||
				expected.Nodes[i].Path != actual.Nodes[i].Path || expected.Nodes[i].Class != actual.Nodes[i].Class)
			{
				const FNode& node = i < expected.Nodes.size() ? expected.Nodes[i] : actual.Nodes[i];
				lines.push_back(std::format("{}: the layout has different widgets, starting at {}", where, node.Name));
				return;	// nothing below can be matched up
			}

			const FNode& a = expected.Nodes[i];
			const FNode& b = actual.Nodes[i];
			if (!SamePlace(a, b) && moved++ == 0)
			{
				first = std::format("{}: expected {} x {} at ({}, {}), got {} x {} at ({}, {})", a.Name,
					a.Size.x, a.Size.y, a.Position.x, a.Position.y, b.Size.x, b.Size.y, b.Position.x, b.Position.y);
			}
		}
		if (moved > 0)
			lines.push_back(std::format("{}: the layout of {} of {} widgets differs. First is {}", where, moved, nodeCount, first));

		// - Clicks and drawing -

		int clicks = 0, points = 0;
		std::string firstClick, firstPoint;
		for (size_t i = 0; i < grid.size(); i++)
		{
			if (expected.Hits[i] != actual.Hits[i] && clicks++ == 0)
			{
				auto name = [&](int node) { return node < 0 ? std::string("nothing") : expected.Nodes[node].Name; };
				firstClick = std::format("({:.1f}, {:.1f}): expected {}, got {}", grid[i].x, grid[i].y, name(expected.Hits[i]), name(actual.Hits[i]));
			}

			const bool same = std::ranges::equal(expected.Covers[i], actual.Covers[i], [](const FCover& a, const FCover& b) { return a.Matches(b); });
			if (!same && points++ == 0)
			{
				firstPoint = std::format("({:.1f}, {:.1f}): expected {}, got {}", grid[i].x, grid[i].y,
					DescribeCovers(expected.Covers[i]), DescribeCovers(actual.Covers[i]));
			}
		}
		if (clicks > 0)
			lines.push_back(std::format("{}: {} of {} clicks differ. First at {}", where, clicks, grid.size(), firstClick));
		if (points > 0)
			lines.push_back(std::format("{}: the drawing differs at {} of {} points. First at {}", where, points, grid.size(), firstPoint));
	}

	namespace
	{
		// A widget that exists at some point in a scene, and where to find it in any copy of the scene.
		struct FTarget
		{
			Ref<FWidget> Widget;
			size_t Step;	// the change that added it, or 0
			std::string Path;
		};
	}

	static std::vector<FTarget> FindTargets(const FBuild& build, const std::vector<FChange>& changes)
	{
		std::vector<FTarget> targets;
		const Ref<FWidget> root = build();
		Scene scene(root);

		for (size_t step = 0; step <= changes.size(); step++)
		{
			if (step > 0)
				changes[step - 1](scene);

			Visit(root, "root", [&](Ref<FWidget> widget, const std::string& path)
			{
				if (std::ranges::none_of(targets, [&](const FTarget& target) { return target.Widget == widget; }))
					targets.push_back({ widget, step, path });
			});
		}
		return targets;
	}

	static void OpenLayerVersions(FTestApp& app, const FBuild& build, const std::vector<FChange>& changes, std::vector<FVersion>& versions)
	{
		auto setAll = [](FVersion& version, bool on)
		{
			version.SetLayers = [root = version.Root, on](size_t)
			{
				Visit(root, "root", [on](Ref<FWidget> widget, const std::string&) { SetOwnLayer(*widget, on); });
			};
		};

		setAll(versions.emplace_back(OpenVersion(app, build, "with no forced layers")), false);
		setAll(versions.emplace_back(OpenVersion(app, build, "with every widget in its own layer")), true);

		for (const FTarget& target : FindTargets(build, changes))
		{
			FVersion& version = versions.emplace_back(OpenVersion(app, build, std::format("with \"{}\" in its own layer", NameOf(*target.Widget, target.Path))));

			// Found once and then remembered, because later changes can move it.
			version.SetLayers = [root = version.Root, addedAt = target.Step, path = target.Path, found = Ref<FWidget>()](size_t step) mutable
			{
				if (step == addedAt)
					Visit(root, "root", [&](Ref<FWidget> widget, const std::string& p) { if (p == path) found = widget; });
				if (found)
					SetOwnLayer(*found, true);
			};
		}
	}

	static void RunVersions(const FBuild& build, const std::vector<FChange>& changes, FCompareOptions options, std::vector<std::string>& lines)
	{
		const std::vector<FVec2> grid = GridPoints();

		// One application, so every version shares a font atlas and the same letter has the same uv.
		FTestApp app;
		app.Platform.MousePosition = FVec2(-100, -100);

		try
		{
			const FVersion written = OpenVersion(app, build, "as written");
			std::vector<FVersion> versions;
			if (!options.SkipLayers)
				OpenLayerVersions(app, build, changes, versions);

			for (size_t step = 0; step <= changes.size(); step++)
			{
				const std::string when = step == 0 ? "at the start" : std::format("after change {}", step);

				if (step > 0)
				{
					Scene scene(written.Root);
					changes[step - 1](scene);
				}
				for (FVersion& version : versions)
				{
					if (step > 0)
					{
						Scene scene(version.Root);
						changes[step - 1](scene);
					}
					version.SetLayers(step);
				}

				FVersion fresh;
				const bool checkHistory = step > 0 && !options.SkipHistory;
				if (checkHistory)
				{
					fresh = OpenVersion(app, build, "compared with the same scene built fresh");
					Scene scene(fresh.Root);
					for (size_t i = 0; i < step; i++)
						changes[i](scene);
				}

				app.Tick();

				const FResult expected = Capture(app, written, grid);
				if (step == 0 && std::ranges::all_of(expected.Covers, [](const std::vector<FCover>& covers) { return covers.empty(); }))
					lines.push_back("at the start: the scene draws nothing, so there is nothing to compare");

				for (const FVersion& version : versions)
					Compare(expected, Capture(app, version, grid), grid, when + ", " + version.Label, lines);

				if (checkHistory)
				{
					Compare(Capture(app, fresh, grid), expected, grid, when + ", " + fresh.Label, lines);
					fresh.Surface->Close();
				}
			}
		}
		catch (const std::exception& e)
		{
			lines.push_back(std::string("the scene couldn't be compared: ") + e.what());
		}
	}

	std::vector<std::string> FindDifferences(const FBuild& build, const std::vector<FChange>& changes, FCompareOptions options)
	{
		std::vector<std::string> lines;
		const int errorsBefore = FTestApp::ErrorCount();

		RunVersions(build, changes, options, lines);

		// Counted after the application has closed, as closing can log errors too.
		if (const int errors = FTestApp::ErrorCount() - errorsBefore; errors > 0)
			lines.push_back(std::format("FusionUI logged {} errors, see above", errors));

		return lines;
	}

	void CheckConsistent(const FBuild& build, const std::vector<FChange>& changes, FCompareOptions options, std::source_location where)
	{
		for (const std::string& line : FindDifferences(build, changes, options))
			ADD_FAILURE_AT(where.file_name(), (int)where.line()) << line;
	}
}
