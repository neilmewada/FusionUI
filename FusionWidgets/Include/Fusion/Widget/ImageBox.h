#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    //! @brief Shows an image or an icon. It is as big as the image, unless Width and Height are set.
    class FUSIONWIDGETS_API FImageBox : public FWidget
    {
        FUSION_WIDGET(FImageBox, FWidget)
    protected:

        FImageBox();

    public:

        FVec2 MeasureContent(FVec2 availableSize) override;

        void Paint(FPainter& painter) override;

    private: // - Internal -

        //! @brief Zero if there is no such image.
        FVec2 GetImageSize() const;

    public: // - Fusion Properties -

        //! @brief The path of the image, like "embed:/Icons/File.png".
        FUSION_LAYOUT_PROPERTY(FName, Image);

        FUSION_STYLE_PROPERTIES(
            (FColor,    Tint, Paint),
            (EImageFit, Fit,  Paint)
        );

    };

} // namespace Fusion
