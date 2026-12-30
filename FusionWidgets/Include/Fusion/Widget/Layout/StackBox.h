#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    enum class EStackDirection : u8
    {
        Horizontal,
        Vertical
    };
    FUSION_ENUM_CLASS(EStackDirection);

    class FUSIONWIDGETS_API FStackBox : public FContainerWidget
    {
        FUSION_WIDGET(FStackBox, FContainerWidget)
    public:

        FStackBox();

        // - Layout -

        FVec2 MeasureContent(FVec2 availableSize) override;

        void ArrangeContent(FVec2 finalSize) override;

    public: // - Fusion Properties - 

        FUSION_LAYOUT_PROPERTY(f32, Spacing);
        FUSION_LAYOUT_PROPERTY(EStackDirection, Direction);
        FUSION_LAYOUT_PROPERTY(EHAlign, ContentHAlign);
        FUSION_LAYOUT_PROPERTY(EVAlign, ContentVAlign);

    };
    
    class FUSIONWIDGETS_API FVerticalStack : public FStackBox
    {
        FUSION_WIDGET(FVerticalStack, FStackBox)
    public:

        FVerticalStack()
        {
            m_Direction = EStackDirection::Vertical;
        }

        void OnPropertyModified(const FName& propertyName) override;
        
    };

    class FUSIONWIDGETS_API FHorizontalStack : public FStackBox
    {
        FUSION_WIDGET(FHorizontalStack, FStackBox)
    public:

        FHorizontalStack()
        {
            m_Direction = EStackDirection::Horizontal;
        }

        void OnPropertyModified(const FName& propertyName) override;

    };

} // namespace Fusion
