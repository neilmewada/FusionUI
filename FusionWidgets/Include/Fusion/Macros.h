// ReSharper disable CppInconsistentNaming
#pragma once

#include <optional>

#define FNew(WidgetClass, ...) \
    (* ::Fusion::NewObject<WidgetClass>(this, ##__VA_ARGS__))

#define FAssignNew(WidgetClass, VariableName) FNew(WidgetClass).Assign(VariableName)

#define FUSION_WIDGET(WidgetClass, SuperClass)\
	FUSION_CLASS(WidgetClass, SuperClass)

// The setters are thin on purpose: the logic is in FWidget::SetPropertyValue() and ChangeStyleProperty().
// DirtyFlags is the name of an EPropertyDirtyFlags value.
#define __FUSION_PROPERTY(PropertyType, PropertyName, DirtyFlags)\
    protected:\
		PropertyType m_##PropertyName = {};\
    public:\
		PropertyType PropertyName() const { return m_##PropertyName; }\
		template<typename TSelf>\
		TSelf& PropertyName(this TSelf& self, PropertyType const& value) {\
			ZoneScoped;\
			thread_local const Fusion::FName nameValue = #PropertyName;\
			self.SetPropertyValue(self.m_##PropertyName, value, nameValue, Fusion::EPropertyDirtyFlags::DirtyFlags);\
			return self;\
		}\
		void __SetStyled_##PropertyName(PropertyType const& value) { PropertyName(value); }\
		void __SetAnimated_##PropertyName(PropertyType const& value) { PropertyName(value); }

#define __FUSION_PROPERTY_FORWARD(PropertyType, PropertyName, m_ForwardingVariable, ForwardingPropertyName)\
	PropertyType PropertyName() const { FUSION_ASSERT(m_ForwardingVariable != nullptr, "Forward property " #PropertyName " called on a nullptr forward object."); return m_ForwardingVariable->ForwardingPropertyName(); }\
	template<typename TSelf>\
	TSelf& PropertyName(this TSelf& self, PropertyType const& value) {\
		FUSION_ASSERT(self.m_ForwardingVariable != nullptr, "Forward property " #PropertyName " called on a nullptr forward object.");\
		self.m_ForwardingVariable->ForwardingPropertyName(value);\
		return self;\
	}\
	void __SetStyled_##PropertyName(PropertyType const& value) {\
		static_assert(std::is_same_v<std::remove_cvref_t<decltype(std::declval<TPtrType<decltype(m_ForwardingVariable)>::Type>().ForwardingPropertyName())>, PropertyType>, "Property Type mismatch with the wrapped property.");\
		FUSION_ASSERT(m_ForwardingVariable != nullptr, "Forward property " #PropertyName " called on a nullptr forward object.");\
		m_ForwardingVariable->__SetStyled_##ForwardingPropertyName(value);\
	}\
	void __SetAnimated_##PropertyName(PropertyType const& value) {\
		FUSION_ASSERT(m_ForwardingVariable != nullptr, "Forward property " #PropertyName " called on a nullptr forward object.");\
		m_ForwardingVariable->__SetAnimated_##ForwardingPropertyName(value);\
	}\

#define FUSION_PROPERTY_FORWARD(PropertyType, PropertyName, m_ForwardingVariable, ForwardingPropertyName) __FUSION_PROPERTY_FORWARD(PropertyType, PropertyName, m_ForwardingVariable, ForwardingPropertyName)

#define __FUSION_STYLE_PROPERTY(PropertyType, PropertyName, DirtyFlags)\
    protected:\
		::Fusion::TStyleProperty<PropertyType> m_##PropertyName = {};\
    public:\
		using __StylableProperty_##PropertyName = PropertyType;\
		PropertyType PropertyName() const { return m_##PropertyName.Get(); }\
		template<typename TSelf>\
		TSelf& PropertyName(this TSelf& self, PropertyType const& value) {\
			ZoneScoped;\
			thread_local const ::Fusion::FName nameValue = #PropertyName;\
			self.ChangeStyleProperty(self.m_##PropertyName, nameValue, ::Fusion::EPropertyDirtyFlags::DirtyFlags, [&]{ self.m_##PropertyName.SetInline(value); });\
			return self;\
		}\
		void __SetStyled_##PropertyName(PropertyType const& value) {\
			ZoneScoped;\
			thread_local const Fusion::FName nameValue = #PropertyName;\
			this->ChangeStyleProperty(this->m_##PropertyName, nameValue, ::Fusion::EPropertyDirtyFlags::DirtyFlags, [&]{ this->m_##PropertyName.SetStyled(value); });\
		}\
		void __SetAnimated_##PropertyName(PropertyType const& value) {\
			ZoneScoped;\
			thread_local const Fusion::FName nameValue = #PropertyName;\
			this->ChangeStyleProperty(this->m_##PropertyName, nameValue, ::Fusion::EPropertyDirtyFlags::DirtyFlags, [&]{ this->m_##PropertyName.SetInline(value); });\
		}


#define FUSION_PROPERTY(PropertyType, PropertyName) __FUSION_PROPERTY(PropertyType, PropertyName, Paint)
#define FUSION_LAYOUT_PROPERTY(PropertyType, PropertyName) __FUSION_PROPERTY(PropertyType, PropertyName, Layout)

#define FUSION_STATE_PROPERTY(PropertyType, PropertyName) __FUSION_PROPERTY(PropertyType, PropertyName, None)

#define FUSION_PROPERTY_GET(PropertyType, PropertyName) \
	PropertyType PropertyName() const

#define FUSION_PROPERTY_SET(PropertyType, PropertyName) \
	template<typename TSelf>\
	TSelf& PropertyName(this TSelf& self, PropertyType value)

#define FUSION_SIGNAL(SignalType, SignalName, ...)\
	protected:\
		SignalType m_##SignalName;\
	public:\
		auto& SignalName() { return this->m_##SignalName; }\
		template<typename TSelf, typename THandler>\
		TSelf& SignalName(this TSelf& self, const THandler& handler)\
		{\
			self.m_##SignalName.Add(handler);\
			return self;\
		}\
		template<typename TSelf, typename THandler>\
		TSelf& SignalName(this TSelf& self, FSignalHandle& outHandle, const THandler& handler)\
		{\
			outHandle = self.m_##SignalName.Add(handler);\
			return self;\
		}

// Each style property goes through these steps, in this order:
// 1. Find the target: the style's value for the current state, or else the constructor's default.
// 2. If code has set the property, store the target underneath. Nobody can see it, so there is no transition,
//    and a running animation belongs to the code.
// 3. Stop if the property is already heading there. Comparing with where it is now would leave the old transition
//    running when a state flips back before the value has moved.
// 4. Start the transition, if there is one. Otherwise stop the old one first, so that it can't overwrite the target.
#define __FUSION_APPLY_STYLE(PropertyName)\
	{\
		using FPropertyType = __StylableProperty_##PropertyName;\
		FPropertyType target;\
		if (!style.TryGet(#PropertyName, target, GetStyleState()))\
			target = m_##PropertyName.GetDefault();\
		if (m_##PropertyName.HasInline())\
		{\
			__SetStyled_##PropertyName(target);\
		}\
		else\
		{\
			const FPropertyType* transitionTarget = nullptr;\
			if constexpr (FAnimatable<FPropertyType>::Supported)\
				transitionTarget = FAnimate::FindTarget<FPropertyType>(this, #PropertyName);\
			bool alreadyHeadingThere = false;\
			if constexpr (TFEquitable<FPropertyType>::Value)\
				alreadyHeadingThere = TFEquitable<FPropertyType>::AreEqual(transitionTarget ? *transitionTarget : m_##PropertyName.GetStyled(), target);\
			if (!alreadyHeadingThere)\
			{\
				FTransition transition;\
				if constexpr (FAnimatable<FPropertyType>::Supported)\
				{\
					if (!style.TryGetTransition(#PropertyName, transition))\
						transition.Type = ETransitionType::None;\
					if (transition.Type == ETransitionType::Tween)\
					{\
						__FAnimate(Tween, this, PropertyName, __SetStyled_)\
						.To(target)\
						.Duration(transition.Tween.Duration)\
						.Easing(transition.Tween.Easing)\
						.Delay(transition.Tween.Delay)\
						.Play();\
					}\
					else if (transition.Type == ETransitionType::Spring)\
					{\
						__FAnimate(Spring, this, PropertyName, __SetStyled_)\
						.Target(target)\
						.Damping(transition.Spring.Damping)\
						.Stiffness(transition.Spring.Stiffness)\
						.Delay(transition.Spring.Delay)\
						.Play();\
					}\
				}\
				if (transition.Type == ETransitionType::None)\
				{\
					if (transitionTarget)\
						GetApplication()->TerminateAnimation(this, #PropertyName);\
					__SetStyled_##PropertyName(target);\
				}\
			}\
		}\
	}

#define FUSION_APPLY_STYLES(...) FUSION_FOR_EACH(FUSION_APPLY_STYLE, __VA_ARGS__)

// Per-tuple helpers used by FUSION_STYLE_PROPERTIES.
// Each tuple is a parenthesised (Type, Name, DirtyKind) token group
// where DirtyKind is Paint or Layout.

// Dirty-kind dispatch — maps the trailing tag to the right property macro.
#define __FUSION_SP_PROP_Paint(Type, Name, ...)   __FUSION_STYLE_PROPERTY(Type, Name, Paint)
#define __FUSION_SP_PROP_Layout(Type, Name, ...)  __FUSION_STYLE_PROPERTY(Type, Name, Layout)
#define __FUSION_SP_PROP_LayoutAndPaint(Type, Name, ...)  __FUSION_STYLE_PROPERTY(Type, Name, LayoutAndPaint)
#define __FUSION_SP_PROP_PaintAndLayout(Type, Name, ...)  __FUSION_STYLE_PROPERTY(Type, Name, LayoutAndPaint)
//#define __FUSION_SP_PROP_Forward(Type, Name, m_ForwardVariable, ForwardVariableName)   FUSION_PROPERTY_FORWARD(Type, Name, m_ForwardVariable, ForwardVariableName)

// DECL: unpack via juxtaposition, then dispatch on the trailing DirtyKind tag.
#define __FUSION_SP_DECL(Tuple)							__FUSION_SP_DECL_I Tuple
#define __FUSION_SP_DECL_I(Type, Name, DirtyKind, ...)  FUSION_CONCATENATE(__FUSION_SP_PROP_, DirtyKind)(Type, Name, __VA_ARGS__)

// APPLY: extract Name (2nd element) with an extra indirection so it is fully
//        expanded before reaching the # / ## operators inside __FUSION_APPLY_STYLE.
#define __FUSION_SP_APPLY(Tuple)							__FUSION_SP_APPLY_I Tuple
#define __FUSION_SP_APPLY_I(Type, Name, DirtyKind, ...)		FUSION_CONCATENATE(__FUSION_SP_APPLY_PROP_, DirtyKind)(Type, Name, __VA_ARGS__)

#define __FUSION_SP_APPLY_PROP_Layout(Type, Name, ...)					__FUSION_APPLY_STYLE(Name)
#define __FUSION_SP_APPLY_PROP_Paint(Type, Name, ...)					__FUSION_APPLY_STYLE(Name)
#define __FUSION_SP_APPLY_PROP_LayoutAndPaint(Type, Name, ...)			__FUSION_APPLY_STYLE(Name)
#define __FUSION_SP_APPLY_PROP_PaintAndLayout(Type, Name, ...)			__FUSION_APPLY_STYLE(Name)

// For internal use only! Do not use this!
#define __FUSION_STYLE_PROPERTIES_FWIDGET(...) \
    FUSION_MACRO_EXPAND(FUSION_FOR_EACH(__FUSION_SP_DECL, __VA_ARGS__)) \
    virtual void ApplyStyle(FStyle& style) \
    {\
		ZoneScoped;\
        FUSION_MACRO_EXPAND(FUSION_FOR_EACH(__FUSION_SP_APPLY, __VA_ARGS__)) \
    }

// Declares every (Type, Name, DirtyKind) style property AND generates the ApplyStyle override.
// Replaces individual FUSION_STYLE_PROPERTY calls + the hand-written ApplyStyle body.
// DirtyKind can be one of these: Layout, Paint, LayoutAndPaint or PaintAndLayout
#define FUSION_STYLE_PROPERTIES(...) \
    FUSION_MACRO_EXPAND(FUSION_FOR_EACH(__FUSION_SP_DECL, __VA_ARGS__)) \
    void ApplyStyle(FStyle& style) override \
    { \
		ZoneScoped;\
        Super::ApplyStyle(style); \
        FUSION_MACRO_EXPAND(FUSION_FOR_EACH(__FUSION_SP_APPLY, __VA_ARGS__)) \
    }
#define __FUSION_SLOT_DECL(i, Tuple)    __FUSION_SLOT_DECL_2(i, FUSION_UNPACK Tuple)
#define __FUSION_SLOT_DECL_2(i, ...)    FUSION_MACRO_EXPAND(__FUSION_SLOT_DECL_I(i, __VA_ARGS__))
#define __FUSION_SLOT_DECL_I(i, Type, Name)\
	private:\
	    Ref<Type> m_##Name;\
	public:\
	    Ref<Type> Name() const { return m_##Name; }\
	    auto& Name(this auto& self, Type& widget)\
	    {\
			if (self.m_##Name == &widget) return self;\
			/* Detach before storing: the old parent may be this widget, and detaching clears every slot holding it. */\
			Ref<Type> newWidget = &widget;\
			newWidget->DetachFromParent();\
	        self.m_##Name = newWidget;\
			self.SetSlotWidget(static_cast<Self&>(self).Super::GetSlotCount() + i, self.m_##Name);\
			thread_local const FName slotName = #Name;\
			static_cast<Self&>(self).OnSlotSet(slotName);\
	        return self;\
	    }

#define __FUSION_SLOT_CHECK(i, Tuple) __FUSION_SLOT_CHECK_2(i, FUSION_UNPACK Tuple)
#define __FUSION_SLOT_CHECK_2(i, ...) FUSION_MACRO_EXPAND(__FUSION_SLOT_CHECK_I(i, __VA_ARGS__))
#define __FUSION_SLOT_CHECK_I(i, Type, Name) if (slot - startSlot == i && widget->IsOfStaticType<Type>()) return true;

#define __FUSION_SLOT_DETACH(Tuple)         __FUSION_SLOT_DETACH_I Tuple
#define __FUSION_SLOT_DETACH_I(Type, Name)  if (m_##Name.Get() == child.Get()) m_##Name = nullptr;

#define FUSION_SLOTS(...)\
	FUSION_MACRO_EXPAND(FUSION_FOR_EACH_I(__FUSION_SLOT_DECL, __VA_ARGS__))\
	public:\
		u32 GetSlotCount() override { return FUSION_ARG_COUNT(__VA_ARGS__) + Super::GetSlotCount(); }\
		bool IsValidSlotWidget(u32 slot, FWidget* widget) override {\
			if (slot >= GetSlotCount() || widget == nullptr) return false;\
			if (slot < Super::GetSlotCount()) return Super::IsValidSlotWidget(slot, widget);\
			u32 startSlot = Super::GetSlotCount();\
			FUSION_MACRO_EXPAND(FUSION_FOR_EACH_I(__FUSION_SLOT_CHECK, __VA_ARGS__))\
			return false;\
		}\
		void DetachChild(Ref<FWidget> child) override {\
	        FUSION_MACRO_EXPAND(FUSION_FOR_EACH(__FUSION_SLOT_DETACH, __VA_ARGS__))\
	        Super::DetachChild(child);\
		}

// Only passes on the property's name, getter and setter. The logic is in FAnimate.
#define __FAnimate(Kind, widgetPtr, PropertyName, SetterPrefix)\
    ::Fusion::FAnimate::Kind(#PropertyName, widgetPtr,\
        [](const auto& animWidget) { return animWidget.PropertyName(); },\
        [](auto& animWidget, const auto& animValue) { animWidget.SetterPrefix##PropertyName(animValue); })

#define FAnimate_Tween(widgetPtr, PropertyName) __FAnimate(Tween, widgetPtr, PropertyName, __SetAnimated_)
#define FAnimate_Spring(widgetPtr, PropertyName) __FAnimate(Spring, widgetPtr, PropertyName, __SetAnimated_)
