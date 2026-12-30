#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    FUSION_SIGNAL_TYPE(FComboBoxSignal, int index);

    class FUSIONWIDGETS_API FComboBox : public FDecoratedWidget
    {
        FUSION_WIDGET(FComboBox, FDecoratedWidget)
    protected:

        FComboBox();

        FVec2 MeasureContent(FVec2 availableSize) override;

        void Paint(FPainter& painter) override;

        // - Input -

        void OnMouseEnter(FMouseEvent& event) override;
        void OnMouseLeave(FMouseEvent& event) override;

        FEventReply OnMouseButtonDown(FMouseEvent& event) override;
        FEventReply OnMouseButtonUp(FMouseEvent& event) override;

        FEventReply OnKeyDown(FKeyEvent& event) override;
        FEventReply OnKeyUp(FKeyEvent& event) override;

        void OnFocusChanged(FFocusEvent& event) override;

        void OnDisabled() override;

        void SetParentSurfaceRecursive(Ref<FSurface> surface) override;

    public: // - Public API -



    private: // - Internal -

        void OpenPopup();
        void ClosePopup();

        void OnListBoxSelectionChanged(int index);

        WeakRef<FPopup> m_Popup;

    public: // - Fusion Properties -

        FUSION_LAYOUT_PROPERTY(TArray<FString>, Options);

        //! @brief -1 if nothing is selected. Setting it from code does not send OnSelectionChanged.
        FUSION_PROPERTY(int, SelectedItemIndex);

        //! @brief The user picked a different option.
        FUSION_SIGNAL(FComboBoxSignal, OnSelectionChanged);

        FUSION_STYLE_PROPERTIES(
			(FColor,           TextColor,     Paint),
			(FFont,            Font,          LayoutAndPaint),
            (EHAlign,          TextHAlign,    Paint),
			(FAffineTransform, TextTransform, Paint)
        );

    };

} // namespace Fusion
