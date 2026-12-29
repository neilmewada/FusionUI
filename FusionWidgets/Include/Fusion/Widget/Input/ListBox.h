#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    class FScrollBox;

    class FUSIONWIDGETS_API FListBoxItem : public FButton
    {
        FUSION_WIDGET(FListBoxItem, FButton)
    protected:

        FListBoxItem();

        void Construct() override;

    public:

    private:

        Ref<FLabel> m_Label;
    };
    
    class FUSIONWIDGETS_API FListBox : public FDecoratedBox
    {
        FUSION_WIDGET(FListBox, FDecoratedBox)
    protected:

        FListBox();

        void Construct() override;

    public: // - Public API -


    protected: // - Internal -

        Ref<FScrollBox> m_ScrollBox;

    public: // - Fusion Properties -

    };

} // namespace Fusion
