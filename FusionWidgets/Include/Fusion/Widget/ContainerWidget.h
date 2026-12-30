#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    
    class FUSIONWIDGETS_API FContainerWidget : public FWidget
    {
        FUSION_CLASS(FContainerWidget, FWidget)
    public:

        FContainerWidget();

        // - Public API -

        FShape GetClipShape() const override { return ClipContent() ? ClipShape() : EShapeType::None; }

        void SetParentSurfaceRecursive(Ref<FSurface> surface) override;

        void AddChildWidget(Ref<FWidget> childWidget);

        void AddChild(FWidget& child)
        {
            AddChildWidget(&child);
        }

        void RemoveChildWidget(Ref<FWidget> childWidget);

        void RemoveAllChildren();

        void DetachChild(Ref<FWidget> child) override;

        void SetChildIndex(Ref<FWidget> childWidget, int index);

        int GetChildCount() override { return (u32)m_Children.Size(); }

        Ref<FWidget> GetChildAt(u32 index) override
        {
            if (index >= (u32)m_Children.Size())
            {
                return nullptr;
            }
            return m_Children[index];
        }

        template<typename... TArgs>
        struct TValidate_Children : TFFalseType
        {};

        template<typename T>
        struct TValidate_Children<T> : TFBoolConst<TFIsDerivedClass<FWidget, T>::Value or TFIsDerivedClass<FWidgetBuilder, T>::Value>
        {};

        template<typename TFirst, typename... TRest>
        struct TValidate_Children<TFirst, TRest...> : TFBoolConst<TValidate_Children<TFirst>::Value and TValidate_Children<TRest...>::Value>
        {};

        template<typename TSelf, typename... TArgs> requires TValidate_Children<TArgs...>::Value and (sizeof...(TArgs) > 0)
            TSelf& operator()(this TSelf& self, const TArgs&... childWidget)
        {
            using TupleType = std::tuple<const TArgs&...>;
            TupleType args = { childWidget... };

            constexpr_for<0, sizeof...(TArgs), 1>([&](auto i)
                {
                    using ArgTypeBase = std::tuple_element_t<i(), TupleType>;
                    using ArgType = std::remove_cvref_t<ArgTypeBase>;
                    if constexpr (TFIsDerivedClass<FWidget, ArgType>::Value)
                    {
                        self.AddChildWidget(const_cast<ArgType*>(&std::get<i()>(args)));
                    }
                    else if constexpr (TFIsDerivedClass<FWidgetBuilder, ArgType>::Value)
                    {
                        const_cast<ArgType*>(&std::get<i()>(args))->Build(&self);
                    }
                });

            return self;
        }

    private: // - Internal -

        void SetWidgetFlagInternal(EWidgetFlags flag, bool set);

        TArray<Ref<FWidget>> m_Children;

    public: // - Fusion Properties -

        FUSION_PROPERTY_SET(bool, ForcePaintBoundary)
        {
            if (self.TestWidgetFlags(EWidgetFlags::ForcePaintBoundary) == value)
                return self;

            self.SetWidgetFlagInternal(EWidgetFlags::ForcePaintBoundary, value);
            self.UpdateBoundaryFlags();
            return self;
        }

        FUSION_PROPERTY(FShape, ClipShape);
        FUSION_PROPERTY(bool, ClipContent);
    };

} // namespace Fusion
