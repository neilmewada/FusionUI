// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	//! @brief A flat list of rows without a header.
	class TestRowModel : public FItemModel
	{
		FUSION_CLASS(TestRowModel, FItemModel)
	public:

		u32 RowCount = 5;

		bool HasIcons([[maybe_unused]] u32 column) override { return false; }
		u32 GetColumnCount([[maybe_unused]] const FModelIndex& parent) override { return 1; }
		u32 GetRowCount(const FModelIndex& parent) override { return parent.IsValid() ? 0 : RowCount; }
		FModelIndex GetParent([[maybe_unused]] const FModelIndex& index) override { return {}; }
		FVariant GetItemData([[maybe_unused]] const FModelIndex& index, EItemRole role) override { return role == EItemRole::Content ? FVariant("Row") : FVariant(); }

		FModelIndex GetIndex(u32 row, u32 column, const FModelIndex& parent) override
		{
			return parent.IsValid() ? FModelIndex() : CreateIndex(row, column, row + 1);
		}
	};

	class TreeViewTests : public FWidgetTest
	{
	protected:

		static constexpr f32 kRowHeight = 20.0f;

		Ref<FTreeView> Tree;
		Ref<TestRowModel> Model;

		void ShowTree(int rowCount = 5)
		{
			Model = NewObject<TestRowModel>(nullptr);
			Model->RowCount = rowCount;

			Tree = NewObject<FTreeView>(nullptr);
			Tree->RowHeight(kRowHeight).Model(Model).SelectionMode(FItemView::ExtendedSelection).HAlign(EHAlign::Fill).VAlign(EVAlign::Fill);

			Show(Tree, { 200, 200 });
			Tick();
		}

		static FVec2 RowCenter(int row) { return FVec2(60, (row + 0.5f) * kRowHeight); }

		bool IsSelected(int row) const { return Tree->SelectionModel()->IsSelected(Model->GetIndex(row, 0, {})); }

		bool IsRowFocused(int row) const
		{
			for (Ref<FWidget> widget = WidgetAt(RowCenter(row)); widget; widget = widget->GetParentWidget())
			{
				if (Ref<FTreeViewRow> treeRow = widget->Cast<FTreeViewRow>())
					return treeRow->TestStyleState(EStyleState::Focused);
			}

			ADD_FAILURE() << "No row " << row;
			return false;
		}
	};

	TEST_F(TreeViewTests, ClickingARowFocusesTheTree)
	{
		ShowTree();
		EXPECT_FALSE(IsRowFocused(1));

		Click(RowCenter(1));

		EXPECT_TRUE(IsSelected(1));
		EXPECT_TRUE(IsRowFocused(1));
		EXPECT_TRUE(IsRowFocused(2));
	}

	TEST_F(TreeViewTests, LosingFocusKeepsTheSelection)
	{
		ShowTree();
		Click(RowCenter(1));

		GetSurface()->OnKeyboardLost();
		EXPECT_TRUE(IsSelected(1));
		EXPECT_FALSE(IsRowFocused(1));

		GetSurface()->OnKeyboardGained();
		EXPECT_TRUE(IsRowFocused(1));
	}

	TEST_F(TreeViewTests, RowsScrolledIntoViewAreFocused)
	{
		ShowTree(100);
		Click(RowCenter(1));

		Scroll({ 0, -20 });
		Tick(2);

		EXPECT_TRUE(IsRowFocused(1));
		EXPECT_TRUE(IsRowFocused(8));
	}

	TEST_F(TreeViewTests, DraggingTheScrollbarKeepsTheFocus)
	{
		ShowTree(100);
		Click(RowCenter(1));

		Click({ 195, 10 });

		EXPECT_TRUE(IsRowFocused(1));
	}

	TEST_F(TreeViewTests, ClickingBelowTheRowsDeselectsAndFocuses)
	{
		ShowTree();
		Tree->SelectionModel()->Select(Model->GetIndex(1, 0, {}), FItemSelectionModel::Select_Current);

		Click({ 60, 180 });

		EXPECT_FALSE(IsSelected(1));
		EXPECT_TRUE(IsRowFocused(1));
	}

	TEST_F(TreeViewTests, RightClickSelectsTheRow)
	{
		ShowTree();
		Click(RowCenter(1));

		RightClick(RowCenter(3));

		EXPECT_FALSE(IsSelected(1));
		EXPECT_TRUE(IsSelected(3));
		EXPECT_TRUE(IsRowFocused(3));
	}

	TEST_F(TreeViewTests, RightClickOnASelectedRowKeepsTheSelection)
	{
		ShowTree();
		Tree->SelectionModel()->Select(Model->GetIndex(1, 0, {}), FItemSelectionModel::Select_Current);
		Tree->SelectionModel()->Select(Model->GetIndex(2, 0, {}), FItemSelectionModel::Select_Current);

		RightClick(RowCenter(2));

		EXPECT_TRUE(IsSelected(1));
		EXPECT_TRUE(IsSelected(2));
	}
}
