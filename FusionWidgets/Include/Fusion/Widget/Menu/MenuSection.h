#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    //! @brief Starts a new group of items in an FMenu: a line, with a title before it if there is one.
    class FUSIONWIDGETS_API FMenuSection : public FCompoundWidget
    {
        FUSION_WIDGET(FMenuSection, FCompoundWidget)
    protected:

        FMenuSection();

        void Construct() override;

    private: // - Internal -

        Ref<FLabel> m_Label;

    public: // - Fusion Properties -

        FUSION_PROPERTY_GET(FString, Title)
        {
            return m_Label->Text();
        }

        FUSION_PROPERTY_SET(FString, Title)
        {
            self.m_Label->Text(value).Excluded(value.IsEmpty());
            return self;
        }

    };

} // namespace Fusion
