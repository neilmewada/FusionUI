#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    FItemView::FItemView()
    {
        m_ClipContent    = true;
        m_ClipShape      = FRectangle();

        m_BackgroundClickDeselects = true;

        m_ItemDelegate   = CreateSubobject<FItemViewDelegate>();
        m_SelectionModel = CreateSubobject<FItemSelectionModel>();
        m_SelectionMode  = SingleSelection;

        m_RowChevronSize.SetDefault(10.0f);
        m_RowChevronGap.SetDefault(6.0f);
        m_RowIconGap.SetDefault(6.0f);
        m_RowIconWidth.SetDefault(16.0f);
        m_RowLeftPadding.SetDefault(4.0f);
        m_RowIndentWidth.SetDefault(8.0f);
    }

    void FItemView::Construct()
    {
        Super::Construct();

        m_SelectionModel->OnSelectionChanged().Add(this, &FItemView::OnSelectionChanged);
    }

    void FItemView::OnModelChanged()
    {
        m_SelectionModel->ClearSelection();
    }

    void FItemView::OnSelectionChanged([[maybe_unused]] const FModelIndexList& added, [[maybe_unused]] const FModelIndexList& removed)
    {

    }

}
