#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    FTreeViewRow::FTreeViewRow()
    {
        m_TextColor.SetDefault(FColors::White);
        m_Font.SetDefault(FFont::Regular(FFont::kDefaultFamilyName, FFont::kDefaultPointSize));
        m_ChevronColor.SetDefault(FColors::White);
        m_ChevronHoverColor.SetDefault(FColors::White);
        m_ChevronPressedColor.SetDefault(FColors::White);
    }

    void FTreeViewRow::Construct()
    {
        Super::Construct();

        Child(
            FAssignNew(FHorizontalStack, m_HStack)
            .ContentVAlign(EVAlign::Fill)
            .HAlign(EHAlign::Fill)
            .VAlign(EVAlign::Fill)
        );
    }

    void FTreeViewRow::Paint(FPainter& painter)
    {
        ZoneScoped;

        Super::Paint(painter);

        Ref<FTreeView> treeView = GetTreeView();
        if (!treeView || m_Cells.IsEmpty())
            return;

        Ref<FItemModel> model = treeView->Model();
        if (!model)
            return;

        Ref<FItemViewDelegate> delegate = treeView->ItemDelegate();
        if (!delegate)
            return;

        const FVec2 layoutSize = GetLayoutSize();

        // Column boundaries in header-local space: [0, col1_start, col2_start, ..., headerWidth]
        // Using boundaries instead of child widths gives pixel-accurate alignment with the
        // visual splitter positions regardless of label margins or fill-ratio rounding.
        TArray<f32> boundaries;

        if (Ref<FTreeViewHeader> header = treeView->GetHeader())
        {
            boundaries   = header->GetColumnBoundaries();

            // The row is narrower than the header by the scrollbar width.
            // Clamp the last boundary to the row width so the last column
            // doesn't overflow, while all earlier boundaries stay pixel-perfect.
            if (!boundaries.IsEmpty())
                boundaries.Last() = FMath::Min(boundaries.Last(), layoutSize.width);
        }
        else
        {
            // No header — divide equally by fill ratio hints
            boundaries.Add(0.0f);
            f32 totalFillRatio = 0.0f;
            for (int i = 0; i < m_Cells.Size(); i++)
                totalFillRatio += model->GetColumnFillRatioHint(i);

            f32 cursor = 0.0f;
            for (int i = 0; i < m_Cells.Size(); i++)
            {
                f32 ratio = totalFillRatio > 0.001f
                    ? model->GetColumnFillRatioHint(i) / totalFillRatio
                    : 1.0f / (f32)m_Cells.Size();
                cursor += ratio * layoutSize.width;
                boundaries.Add(cursor);
            }
        }

        const f32 colY        = Padding().top;
        const f32 colH        = layoutSize.y - Padding().top - Padding().bottom;
        const f32 depthIndent = Padding().left;

        // --- Tree connector lines ---
        if (const FPen treeLinePen = treeView->TreeLinePen(); treeLinePen.IsValid() && m_Depth > 0)
        {
            const f32 indentWidth = treeView->RowIndentWidth();
            const f32 rowHeight   = layoutSize.y;
            const f32 centerY     = rowHeight * 0.5f;

            painter.SetPen(treeLinePen);

            // Vertical continuation bars for all ancestor depths except the direct parent
            for (int d = 0; d < m_Depth - 1; d++)
            {
                if (m_ContinuationMask & (1ULL << d))
                {
                    const f32 x = (f32)d * indentWidth + indentWidth * 0.5f;
                    painter.DrawLine(FVec2(x, 0.0f), FVec2(x, rowHeight));
                }
            }

            // Elbow at the direct parent's indent position (depth - 1)
            const f32 elbowX  = (f32)(m_Depth - 1) * indentWidth + indentWidth * 0.5f;
            const bool isLast = !(m_ContinuationMask & (1ULL << m_Depth));

            painter.DrawLine(FVec2(elbowX, 0.0f),    FVec2(elbowX, centerY));     // top half always
            if (!isLast)
                painter.DrawLine(FVec2(elbowX, centerY), FVec2(elbowX, rowHeight)); // bottom half if ├

            // Horizontal arm from elbow to the start of content
            const f32 contentX = (f32)m_Depth * indentWidth;
            painter.DrawLine(FVec2(elbowX, centerY), FVec2(contentX, centerY));
        }

        m_CellLayouts.Clear();

        // --- Paint Content ---
        for (SizeT i = 0; i < m_Cells.Size(); ++i)
        {
            if (i + 1 >= boundaries.Size())
                break;

            const f32 colStart  = boundaries[i] + (i == 0 ? depthIndent : 0.0f);
            const f32 colEnd    = boundaries[i + 1];

            FItemViewCellInfo paintInfo{};
            paintInfo.Rect          = FRect(FVec2(colStart, colY), FVec2(colEnd, colY + colH));
            paintInfo.LeftPadding   = treeView->RowLeftPadding();
            paintInfo.ChevronSize   = treeView->RowChevronSize();
            paintInfo.ChevronGap    = treeView->RowChevronGap();
            paintInfo.IconWidth     = treeView->RowIconWidth();
            paintInfo.IconGap       = treeView->RowIconGap();
            paintInfo.IsExpandable  = treeView->IsExpandable();
            paintInfo.IsExpanded    = treeView->IsExpanded(m_RowIndex);
            paintInfo.TextColor     = TextColor();
            paintInfo.Font          = Font();
            paintInfo.ChevronColor  = ChevronColor();
            if ((int)i == m_HoveredCellIndex && m_HoveredCellItem == EHoveredCellItem::Chevron)
                paintInfo.ChevronColor = m_IsMousePressed ? ChevronPressedColor() : ChevronHoverColor();

            FItemViewLayout itemViewLayout = delegate->PaintCell(painter, m_Cells[i], paintInfo);
            m_CellLayouts.Add(itemViewLayout);
        }
    }

    void FTreeViewRow::SetData(const TArray<FModelIndex>& columns)
    {
        m_Cells = columns;
    }

    void FTreeViewRow::ResetState()
    {
        SetStyleStateFlag(EStyleState::Hovered | EStyleState::Selected, false);
    }

    void FTreeViewRow::OnMouseEnter(FMouseEvent& event)
    {
        Super::OnMouseEnter(event);

        SetStyleStateFlag(EStyleState::Hovered, true);
    }

    FEventReply FTreeViewRow::OnMouseMove(FMouseEvent& event)
    {
        Ref<FTreeView> treeView = GetTreeView();
        if (!treeView || m_Cells.IsEmpty())
            return Super::OnMouseMove(event);

        Ref<FItemViewDelegate> delegate = treeView->ItemDelegate();
        if (!delegate)
            return Super::OnMouseMove(event);

        FVec2 localMousePos = GetGlobalTransform().Inverse().TransformPoint(event.MousePosition);

        int prevHoveredCellIndex = m_HoveredCellIndex;
        EHoveredCellItem prevHoveredCellItem = m_HoveredCellItem;
        m_HoveredCellIndex = -1;
        m_HoveredCellItem = EHoveredCellItem::None;

        for (SizeT i = 0; i < m_CellLayouts.Size(); ++i)
        {
            auto cell = m_CellLayouts[i];
            if (!cell.ChevronRect.IsEmpty() && cell.ChevronRect.Contains(localMousePos))
            {
                m_HoveredCellIndex = (int)i;
                m_HoveredCellItem = EHoveredCellItem::Chevron;
                if (m_HoveredCellItem != prevHoveredCellItem || m_HoveredCellIndex != prevHoveredCellIndex)
                {
                    MarkPaintDirty();
                }
                return FEventReply::Handled();
            }
        }

        if (m_HoveredCellItem != prevHoveredCellItem || m_HoveredCellIndex != prevHoveredCellIndex)
        {
            MarkPaintDirty();
        }

        return Super::OnMouseMove(event);
    }

    void FTreeViewRow::OnMouseLeave(FMouseEvent& event)
    {
        Super::OnMouseLeave(event);

        SetStyleStateFlag(EStyleState::Hovered, false);

        Ref<FTreeView> treeView = GetTreeView();
        if (!treeView || m_Cells.IsEmpty())
            return;

        Ref<FItemViewDelegate> delegate = treeView->ItemDelegate();
        if (!delegate)
            return;

        FVec2 localMousePos = GetGlobalTransform().Inverse().TransformPoint(event.MousePosition);
    }

    FEventReply FTreeViewRow::OnMouseButtonDown(FMouseEvent& event)
    {
        Ref<FTreeView> treeView = GetTreeView();

        if (event.IsRightButton() && treeView)
        {
            // A menu for the selection should still find all of it.
            if (!treeView->SelectionModel()->IsSelected(m_RowIndex))
                treeView->SelectionModel()->Select(m_RowIndex, FItemSelectionModel::Select_Current | FItemSelectionModel::Select_Clear);

            return FEventReply::Handled().Focus(treeView);
        }

        if (event.IsLeftButton())
        {
            if (treeView)
            {
                FVec2 localMousePos = GetGlobalTransform().Inverse().TransformPoint(event.MousePosition);

                for (SizeT i = 0; i < m_CellLayouts.Size(); ++i)
                {
                    auto cell = m_CellLayouts[i];
                    if (event.ClickCount != 2 && !cell.ChevronRect.IsEmpty() && cell.ChevronRect.Contains(localMousePos))
                    {
                        MarkPaintDirty();
                        treeView->GetContent()->ToggleExpanded(m_FlatRowIndex);
                        break;
                    }
                }

                auto selectionFlags = FItemSelectionModel::Select_Current;
                if (treeView->SelectionMode() != FItemView::ExtendedSelection || !event.IsCtrlMultiSelectionModifier())
                    selectionFlags |= FItemSelectionModel::Select_Clear;
                else if (treeView->SelectionMode() == FItemView::ExtendedSelection && event.IsCtrlMultiSelectionModifier())
                    selectionFlags = FItemSelectionModel::Select_Toggle;

                treeView->SelectionModel()->Select(m_RowIndex, selectionFlags);

                if (event.ClickCount == 2)
                {
                    // Double-click: toggle expand/collapse — O(1) via flat index
                    treeView->GetContent()->ToggleExpanded(m_FlatRowIndex);
                }
            }
            m_IsMousePressed = true;

            // The tree and not this row, which shows another item after scrolling.
            return FEventReply::Handled().Focus(treeView);
        }
        return Super::OnMouseButtonDown(event);
    }

    FEventReply FTreeViewRow::OnMouseButtonUp(FMouseEvent& event)
    {
        if (event.IsLeftButton())
        {
            if (m_HoveredCellIndex >= 0 && m_HoveredCellItem == EHoveredCellItem::Chevron)
            {
                MarkPaintDirty();
            }
            m_IsMousePressed = false;
            return FEventReply::Handled();
        }

        return Super::OnMouseButtonUp(event);
    }

} // namespace Fusion
