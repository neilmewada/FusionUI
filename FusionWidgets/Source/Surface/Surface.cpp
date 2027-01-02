#include "Fusion/Widgets.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
	FSurface::FSurface(FName name) : Super(MoveTemp(name))
	{
		
	}

	FSurface::~FSurface()
	{
		if (m_RenderTarget.IsValid())
		{
			FUSION_LOG_ERROR("Surface", "Surface [{}] was destroyed without calling Shutdown(). Its render target is leaked.", GetName());
		}
	}

	bool FSurface::IsSameOrInside(Ref<FSurface> surface, Ref<FSurface> ancestor)
	{
        if (!ancestor)
            return false;

        for (; surface; surface = surface->GetParentSurface())
        {
            if (surface == ancestor)
                return true;
        }

        return false;
	}

	Ref<FNativeSurface> FSurface::GetNativeSurface()
	{
        if (Ref<FNativeSurface> cast = Cast<FNativeSurface>())
        {
            return cast;
        }

        if (Ref<FSurface> parent = GetParentSurface())
        {
            return parent->GetNativeSurface();
        }

        return nullptr;
	}

	Ref<FTheme> FSurface::GetTheme() const
	{
        if (m_Theme)
            return m_Theme;

        if (Ref<FSurface> parent = GetParentSurface())
        {
            return parent->GetTheme();
        }

        if (Ref<FApplicationInstance> application = GetApplication())
        {
            return application->GetTheme();
        }

        return nullptr;
	}

	FWidget* FSurface::HitTestWidget(FVec2 pos, FWidget* widget)
	{
        ZoneScoped;

        if (widget == nullptr)
        {
            widget = m_RootWidget.Get();
            if (!widget)
                return nullptr;
        }

        if (widget->Excluded() || widget->IsFaulted() || !widget->Visible())
            return nullptr;

        // Broad-phase: pos is in widget's own layer space, cachedLayerSpaceAABB is too.
        if (!widget->m_CachedLayerSpaceAABB.Contains(pos))
            return nullptr;

        // convert layer pos → widget local space
        const FVec2 localPos = widget->m_CachedLayerSpaceTransform.Inverse().TransformPoint(pos);
        const bool selfHit = widget->SelfHitTest(localPos);

        if (selfHit && !widget->ShouldHitTestChildren(localPos))
        {
            return widget;
        }

        // Walk children last-to-first (last = painted on top = check first)
        for (int i = (int)widget->GetChildCount() - 1; i >= 0; i--)
        {
            FWidget* child = widget->GetChildAt(i).Get();
            if (!child) continue;

            FVec2 childPos;
            if (child->IsPaintBoundary())
            {
                // Child layer space = parent widget's local space numerically.
                // Convert: parent layer pos → child layer pos via parent widget's transform inverse.
                childPos = widget->m_CachedLayerSpaceTransform.Inverse().TransformPoint(pos);
            }
            else
            {
                childPos = pos;
            }

            if (FWidget* hit = HitTestWidget(childPos, child))
                return hit;
        }

        // Exact self hit test
        if (selfHit)
            return widget;

        return nullptr;
	}

	Ref<FSurface> FSurface::HitTestSurface(FVec2 mousePositionInWindow)
	{
        if (m_bIsClosing)
            return nullptr;

        for (int i = (int)m_ChildSurfaces.Size() - 1; i >= 0; --i)
        {
            if (m_ChildSurfaces[i]->IsNativeSurface())
				continue;

            if (Ref<FSurface> hit = m_ChildSurfaces[i]->HitTestSurface(mousePositionInWindow))
                return hit;
        }

        if (SelfHitTest(mousePositionInWindow))
            return this;
		
		return nullptr;
	}

	bool FSurface::SelfHitTest(FVec2 mousePositionInWindow)
	{
        return m_AcceptsMouse && FRect::FromSize(FVec2(), m_AvailableSize).Contains(WindowToSurfacePoint(mousePositionInWindow));
	}

	bool FSurface::AddChildSurface(Ref<FSurface> surface)
	{
        if (!surface)
            return false;

        Ref<FSurface> self = this;

        if (surface->GetParentSurface() == self || m_ChildSurfaces.Contains(surface)) // Prevents re-adding of a child surface
            return true;

        // Adding itself or an ancestor would create a cycle, and ticking would recurse forever.
        for (Ref<FSurface> ancestor = self; ancestor != nullptr; ancestor = ancestor->GetParentSurface())
        {
            FUSION_ASSERT(ancestor != surface, "Cannot add a surface as a child of itself or of its own descendant.");
        }

        FUSION_ASSERT(GetApplication().IsValid(), "Cannot add a child surface to a parent that has no Application Instance.");

        if (surface->GetParentSurface() != nullptr)
        {
            surface->GetParentSurface()->RemoveChildSurface(surface);
        }

        AttachSubobject(surface);

        m_ChildSurfaces.Add(surface);
        surface->m_Application = GetApplication();
        surface->m_ParentSurface = self;

        if (!surface->Initialize())
        {
            RemoveChildSurface(surface);
            return false;
        }

        surface->MarkCompositeNeeded();

        return true;
	}

	void FSurface::RemoveChildSurface(Ref<FSurface> surface)
	{
        if (!surface)
            return;

        Ref<FSurface> self = this;

        if (surface->GetParentSurface() != self && !m_ChildSurfaces.Contains(surface))
            return;

        // Done while still linked, because widgets may need the surface to release text input.
        surface->ResetInputState();

        if (Ref<FSurface> parent = surface->GetParentSurface(); parent.Get() == this)
        {
            surface->m_ParentSurface = nullptr;
        }

        MarkCompositeNeeded();

        m_ChildSurfaces.Remove(surface); // Just in case the parent does not match. should never happen tho.

        DetachSubobject(surface);
	}

    static void BuildHoverStack(FWidget* leaf, TArray<Ref<FWidget>>& outStack)
    {
        FWidget* w = leaf;
        while (w)
        {
            outStack.Add(w);
            w = w->GetParentWidget().Get();
        }
    }

	void FSurface::DispatchMouseEvents()
	{
        ZoneScoped;

        Ref<FApplicationInstance> application = GetApplication();
        if (!application)
            return;

        // - Mouse Pos

        FVec2 windowMousePos = application->GetWindowMousePos();
        FVec2 prevWindowMousePos = application->GetPrevWindowMousePos();
        FVec2 wheelDelta = application->GetMouseWheelDelta();

        FVec2 surfaceMousePos = WindowToSurfacePoint(windowMousePos);
        FVec2 prevSurfaceMousePos = WindowToSurfacePoint(prevWindowMousePos);
        FVec2 surfaceMouseDelta = surfaceMousePos - prevSurfaceMousePos;

        // - Mouse Buttons

        EMouseButtonMask curButtonMask = EMouseButtonMask::None;
        if (application->IsMouseButtonHeld(EMouseButton::Left))
        {
            curButtonMask |= EMouseButtonMask::Left;
        }
        if (application->IsMouseButtonHeld(EMouseButton::Right))
        {
            curButtonMask |= EMouseButtonMask::Right;
        }
        if (application->IsMouseButtonHeld(EMouseButton::Middle))
        {
            curButtonMask |= EMouseButtonMask::Middle;
        }
        if (application->IsMouseButtonHeld(EMouseButton::Button4))
        {
            curButtonMask |= EMouseButtonMask::Button4;
        }
        if (application->IsMouseButtonHeld(EMouseButton::Button5))
        {
            curButtonMask |= EMouseButtonMask::Button5;
        }

        // - Key Modifiers

        EKeyModifier keyModifiers = application->GetKeyModifiers();

        // Wayland stops reporting pointer positions once the pointer leaves the
        // surface, so the last known position must not be treated as a hit.
        bool mouseInSurface = application->IsMouseOverWindow() &&
            FRect::FromSize(FVec2(), GetAvailableSize()).Contains(surfaceMousePos);

        Ref<FWidget> captured = m_CapturedWidget.Lock();

        Ref<FWidget> hitWidget = mouseInSurface ? HitTestWidget(surfaceMousePos) : nullptr;

        Ref<FWidget> hoveredWidget = captured.IsValid() ? captured : hitWidget;

        TArray<Ref<FWidget>> newHoverStack;
        BuildHoverStack(hoveredWidget.Get(), newHoverStack);

        UpdateCursor(hoveredWidget, surfaceMousePos);

        // Mouse Leave
        for (WeakRef<FWidget>& weakWidget : m_HoveredWidgetStack)
        {
            Ref<FWidget> widget = weakWidget.Lock();
            if (!widget || newHoverStack.Contains(widget))
                continue;

            FMouseEvent event{};
            event.Type = EEventType::MouseLeave;
            event.Sender = widget;
            event.Target = widget;
            event.MousePosition = surfaceMousePos;
            event.PrevMousePosition = prevSurfaceMousePos;
            event.WheelDelta = wheelDelta;
            event.bIsInside = false;
            event.KeyModifiers = keyModifiers;

            FUSION_TRY
            {
                widget->OnMouseLeave(event);
            }
            FUSION_CATCH (const FException& e)
            {
                widget->SetFaulted();
                FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseLeave(): {}\n{}", widget->GetClassName(), e.what(), e.GetStackTraceString(true));
            }
        }

        // Mouse Enter
        for (int i = (int)newHoverStack.Size() - 1; i >= 0; i--)
        {
            Ref<FWidget> widget = newHoverStack[i];

            bool wasHovered = m_HoveredWidgetStack.Contains(widget);
            if (wasHovered)
                continue;

            FMouseEvent event{};
            event.Type = EEventType::MouseEnter;
            event.Sender = widget;
            event.Target = widget;
            event.MousePosition = surfaceMousePos;
            event.PrevMousePosition = prevSurfaceMousePos;
            event.bIsInside = true;
            event.KeyModifiers = keyModifiers;

            Ref<FWidget> parent = widget->GetParentWidget();

            FUSION_TRY
            {
                widget->OnMouseEnter(event);
            }
            FUSION_CATCH (const FException& e)
            {
                widget->SetFaulted();
                FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseEnter(): {}\n{}", widget->GetClassName(), e.what(), e.GetStackTraceString(true));
            }
        }

        m_HoveredWidgetStack.Clear();
        for (Ref<FWidget> widget : newHoverStack)
            m_HoveredWidgetStack.Add(widget);

        if (hoveredWidget)
        {
            constexpr auto epsilon = std::numeric_limits<float>::epsilon();

            // Mouse Move
            if (abs(surfaceMouseDelta.x) >= epsilon || abs(surfaceMouseDelta.y) >= epsilon)
            {
                FMouseEvent event{};
                event.Type = EEventType::MouseMove;
                event.Sender = hoveredWidget;
                event.MousePosition = surfaceMousePos;
                event.PrevMousePosition = prevSurfaceMousePos;
                event.Buttons = curButtonMask;
                event.bIsInside = true;
                event.KeyModifiers = keyModifiers;

                for (WeakRef<FWidget>& weakWidget : m_HoveredWidgetStack)
                {
                    Ref<FWidget> widget = weakWidget.Lock();
                    if (!widget) continue;

                    event.Sender = widget;
                    event.Target = hoveredWidget;

                    FUSION_TRY
                    {
                        FEventReply reply = widget->OnMouseMove(event);
                        ProcessReply(widget, reply);
                        if (reply.IsHandled())
                            break;
                    }
                    FUSION_CATCH (const FException& e)
                    {
                        widget->SetFaulted();
                        FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseMove(): {}\n{}", widget->GetClassName(), e.what(), e.GetStackTraceString(true));
                    }
                }
            }

            // Mouse Wheel
            if (abs(wheelDelta.x) >= epsilon || abs(wheelDelta.y) >= epsilon)
            {
                for (WeakRef<FWidget>& weakWidget : m_HoveredWidgetStack)
                {
                    Ref<FWidget> widget = weakWidget.Lock();
                    if (!widget) continue;

                    FMouseEvent event{};
                    event.Type = EEventType::MouseWheel;
                    event.Sender = widget;
                    event.Target = hoveredWidget;
                    event.MousePosition = surfaceMousePos;
                    event.PrevMousePosition = prevSurfaceMousePos;
                    event.WheelDelta = wheelDelta;
                    event.Buttons = curButtonMask;
                    event.bIsInside = true;
                    event.KeyModifiers = keyModifiers;

                    FUSION_TRY
                    {
                        FEventReply reply = widget->OnMouseWheel(event);
                        ProcessReply(widget, reply);
                        if (reply.IsHandled())
                            break;
                    }
                    FUSION_CATCH (const FException& e)
                    {
                        widget->SetFaulted();
                        FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseWheel(): {}\n{}", widget->GetClassName(), e.what(), e.GetStackTraceString(true));
                    }
                }
            }
        }

        constexpr EMouseButton kButtons[] = {
            EMouseButton::Left, EMouseButton::Right, EMouseButton::Middle,
            EMouseButton::Button4, EMouseButton::Button5
        };
        constexpr EMouseButtonMask kMasks[] = {
            EMouseButtonMask::Left, EMouseButtonMask::Right, EMouseButtonMask::Middle,
            EMouseButtonMask::Button4, EMouseButtonMask::Button5
        };

        // - Mouse Down/Up

        for (int i = 0; i < 5; i++)
        {
            if (application->IsMouseButtonDown(kButtons[i]))
            {
                Ref<FWidget> target = captured ? captured : hitWidget;

                if (kButtons[i] == EMouseButton::Left || kButtons[i] == EMouseButton::Right)
                {
                    // A click outside of the focused widget clears the focus. The clicked widget will call FocusSelf() if needed.
                    // One inside keeps it, such as on a tree's scrollbar.
                    Ref<FWidget> focused = m_CurFocusedWidget.Lock();
                    Ref<FWidget> widget = target;
                    while (widget && widget != focused)
                        widget = widget->GetParentWidget();

                    m_NextFocusWidget = widget;
                }

                if (target)
                {
                    FMouseEvent downEvent{};
                    downEvent.Type = EEventType::MouseButtonDown;
                    downEvent.Sender = target;
                    downEvent.MousePosition = surfaceMousePos;
                    downEvent.PrevMousePosition = prevSurfaceMousePos;
                    downEvent.Buttons = kMasks[i];
                    downEvent.bIsInside  = true;
                    downEvent.ClickCount = application->GetMouseButtonClicks(kButtons[i]);
                    downEvent.KeyModifiers = keyModifiers;

                    // Bubble up until handled
                    Ref<FWidget> current = target;
                    while (current)
                    {
                        downEvent.Sender = current;
                        Ref<FWidget> parent = current->GetParentWidget();

                        FUSION_TRY
                        {
                            FEventReply reply = current->OnMouseButtonDown(downEvent);
                            ProcessReply(current, reply);
                            if (reply.IsHandled())
                                break;
                        }
                        FUSION_CATCH (const FException& e)
                        {
                            current->SetFaulted();
                            FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseButtonDown(): {}\n{}", current->GetClassName(), e.what(), e.GetStackTraceString(true));

                            if (parent)
                            {
                                parent->MarkLayoutDirty();
                                parent->MarkPaintDirty();
                            }
                            else if (m_RootWidget)
                            {
                                m_RootWidget->MarkLayoutDirty();
                                m_RootWidget->MarkPaintDirty();
                            }
                        }

                        current = parent;
                    }

                    m_PressedWidgetPerButton[i] = target;
                }
            }

            if (application->IsMouseButtonUp(kButtons[i]))
            {
                Ref<FWidget> pressed = m_PressedWidgetPerButton[i].Lock();
                FWidget* upTarget = captured ? captured.Get()
                    : pressed ? pressed.Get()
                    : nullptr;

                if (upTarget)
                {
                    FMouseEvent upEvent{};
                    upEvent.Type = EEventType::MouseButtonUp;
                    upEvent.MousePosition = surfaceMousePos;
                    upEvent.PrevMousePosition = prevSurfaceMousePos;
                    upEvent.Buttons = kMasks[i];
                    upEvent.KeyModifiers = keyModifiers;

                    TArray<Ref<FWidget>> widgetsUnderMouse;
                    BuildHoverStack(hitWidget.Get(), widgetsUnderMouse);

                    // Bubble up from the pressed/captured widget
                    Ref<FWidget> current = upTarget;
                    while (current)
                    {
                        upEvent.Sender = current;
                        // For each widget, so that a press on a button's label and a release on its empty part is a click.
                        upEvent.bIsInside = widgetsUnderMouse.Contains(current);
                        Ref<FWidget> parent = current->GetParentWidget();

                        FUSION_TRY
                        {
                            FEventReply reply = current->OnMouseButtonUp(upEvent);
                            ProcessReply(current, reply);
                            if (reply.IsHandled())
                                break;
                        }
                        FUSION_CATCH (const FException& e)
                        {
                            current->SetFaulted();
                            FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseButtonUp(): {}\n{}", current->GetClassName(), e.what(), e.GetStackTraceString(true));
                        }

                        current = parent;
                    }
                }

                m_PressedWidgetPerButton[i] = nullptr;
            }
        }

        ApplyPendingFocus();
	}

	void FSurface::DispatchKeyEvents()
	{
		ZoneScoped;

		Ref<FApplicationInstance> application = GetApplication();
		if (!application)
			return;

		Ref<FWidget> focusedWidget = m_CurFocusedWidget.Lock();
		if (!focusedWidget)
			return;

		IFPlatformBackend* platform = application->GetPlatformBackend();
		EKeyModifier modifiers = application->GetKeyModifiers();

		// KeyDown
		for (EKeyCode key : platform->GetKeysDownThisTick())
		{
			FKeyEvent event{};
			event.Type = EEventType::KeyDown;
			event.Key = key;
			event.Modifiers = modifiers;

			Ref<FWidget> current = focusedWidget;
			while (current)
			{
				event.Sender = current;
				Ref<FWidget> parent = current->GetParentWidget();

				FUSION_TRY
				{
					FEventReply reply = current->OnKeyDown(event);
					ProcessReply(current, reply);
					if (reply.IsHandled())
						break;
				}
				FUSION_CATCH (const FException& e)
				{
					current->SetFaulted();
					FUSION_LOG_ERROR("Widget", "FException in {}::OnKeyDown(): {}\n{}", current->GetClassName(), e.what(), e.GetStackTraceString(true));
					break;
				}

				current = parent;
			}
		}

		// KeyUp
		for (EKeyCode key : platform->GetKeysUpThisTick())
		{
			FKeyEvent event{};
			event.Type = EEventType::KeyUp;
			event.Key = key;
			event.Modifiers = modifiers;

			Ref<FWidget> current = focusedWidget;
			while (current)
			{
				event.Sender = current;
				Ref<FWidget> parent = current->GetParentWidget();

				FUSION_TRY
				{
					FEventReply reply = current->OnKeyUp(event);
					ProcessReply(current, reply);
					if (reply.IsHandled())
						break;
				}
				FUSION_CATCH (const FException& e)
				{
					current->SetFaulted();
					FUSION_LOG_ERROR("Widget", "FException in {}::OnKeyUp(): {}\n{}", current->GetClassName(), e.what(), e.GetStackTraceString(true));
					break;
				}

				current = parent;
			}
		}

		// TextInput
		FString textInput = platform->GetTextInputThisTick();
		if (!textInput.IsEmpty())
		{
			FTextInputEvent event{};
			event.Type = EEventType::TextInput;
			event.Text = MoveTemp(textInput);

			Ref<FWidget> current = focusedWidget;
			while (current)
			{
				event.Sender = current;
				Ref<FWidget> parent = current->GetParentWidget();

				FUSION_TRY
				{
					FEventReply reply = current->OnTextInput(event);
					ProcessReply(current, reply);
					if (reply.IsHandled())
						break;
				}
				FUSION_CATCH (const FException& e)
				{
					current->SetFaulted();
					FUSION_LOG_ERROR("Widget", "FException in {}::OnTextInput(): {}\n{}", current->GetClassName(), e.what(), e.GetStackTraceString(true));
					break;
				}

				current = parent;
			}
		}

		ApplyPendingFocus();
	}

	void FSurface::OnMouseLeftSurface()
	{
        TArray<WeakRef<FWidget>> hoveredWidgets = m_HoveredWidgetStack;
        m_HoveredWidgetStack.Clear();

        for (WeakRef<FWidget>& weakWidget : hoveredWidgets)
        {
            Ref<FWidget> widget = weakWidget.Lock();
            if (!widget)
                continue;

            FMouseEvent event{};
            event.Type = EEventType::MouseLeave;
            event.Sender = widget;
            event.Target = widget;
            event.bIsInside = false;

            FUSION_TRY
            {
                widget->OnMouseLeave(event);
            }
                FUSION_CATCH(const FException & e)
            {
                widget->SetFaulted();
                FUSION_LOG_ERROR("Widget", "FException in {}::OnMouseLeave(): {}\n{}", widget->GetClassName(), e.what(), e.GetStackTraceString(true));
            }
        }
	}

	void FSurface::OnKeyboardGained()
	{
        Ref<FWidget> focusedWidget = m_CurFocusedWidget.Lock();
        NotifyFocusChanged(focusedWidget, true, focusedWidget);
	}

	void FSurface::OnKeyboardLost()
	{
        NotifyFocusChanged(m_CurFocusedWidget.Lock(), false, nullptr);
	}

	void FSurface::ProcessReply(Ref<FWidget> sender, const FEventReply& reply)
	{
        Ref<FApplicationInstance> application = m_Application.Lock();
        if (!application)
            return;

        switch (m_AcceptsKeyboard ? reply.GetFocusOp() : FEventReply::FocusOp::None)
        {
        case FEventReply::FocusOp::Self:
            m_NextFocusWidget = sender;
            m_bNextFocusFromKeyboard = false;
            break;
        case FEventReply::FocusOp::Widget:
            m_NextFocusWidget = reply.GetFocusWidget();
            m_bNextFocusFromKeyboard = false;
            break;
        case FEventReply::FocusOp::Next:
            m_NextFocusWidget = FindNextFocusable(m_CurFocusedWidget.Lock(), false);
            m_bNextFocusFromKeyboard = true;
            break;
        case FEventReply::FocusOp::Prev:
            m_NextFocusWidget = FindNextFocusable(m_CurFocusedWidget.Lock(), true);
            m_bNextFocusFromKeyboard = true;
            break;
        default:
            break;
        }

        switch (reply.GetMouseCaptureOp())
        {
        case FEventReply::MouseCaptureOp::Capture:
        	m_CapturedWidget = sender;
            m_CapturedWidgetCursorOverride = !reply.GetCursorOverride().IsInherited();
            if (m_CapturedWidgetCursorOverride)
            {
	            application->PushCursorOverride(reply.GetCursorOverride());
            }
        	break;
        case FEventReply::MouseCaptureOp::Release:
            if (m_CapturedWidget == sender)
            {
                if (m_CapturedWidgetCursorOverride)
                {
                    application->PopCursorOverride();
                    m_CapturedWidgetCursorOverride = false;
                }
	            m_CapturedWidget = nullptr;
            }
        	break;
        default:
        	break;
        }
	}

	Ref<FWidget> FSurface::FindNextFocusable(Ref<FWidget> current, bool reverse)
	{
        TArray<Ref<FWidget>> focusable;

        std::function<void(Ref<FWidget>)> collect = [&](Ref<FWidget> widget)
        {
            if (!widget || widget->IsHidden() || widget->IsExcluded() || widget->TestStyleState(EStyleState::Disabled))
                return;

            if (widget->IsFocusable())
                focusable.Add(widget);

            u32 count = widget->GetChildCount();
            for (u32 i = 0; i < count; i++)
                collect(widget->GetChildAt(i));
        };

        collect(m_RootWidget);

        if (focusable.IsEmpty())
            return nullptr;

        if (!current)
            return reverse ? focusable.Last() : focusable[0];

        int idx = -1;
        for (int i = 0; i < (int)focusable.Size(); i++)
        {
            if (focusable[i] == current)
            {
                idx = i;
                break;
            }
        }

        if (idx == -1)
            return reverse ? focusable.Last() : focusable[0];

        int next = reverse
            ? (idx - 1 + (int)focusable.Size()) % (int)focusable.Size()
            : (idx + 1) % (int)focusable.Size();
        return focusable[next];
	}

	void FSurface::NotifyFocusChanged(Ref<FWidget> widget, bool gotFocus, Ref<FWidget> focusedWidget)
	{
        if (!widget)
            return;

        FFocusEvent event{};
        event.Type          = EEventType::FocusChanged;
        event.bGotFocus     = gotFocus;
        event.bFromKeyboard = gotFocus && m_bNextFocusFromKeyboard;
        event.FocusedWidget = focusedWidget;
        event.Sender        = widget;

        FUSION_TRY
        {
            widget->OnFocusChanged(event);
        }
        FUSION_CATCH (const FException& e)
        {
            widget->SetFaulted();
            FUSION_LOG_ERROR("Widget", "FException in {}::OnFocusChanged(): {}\n{}", widget->GetClassName(), e.what(), e.GetStackTraceString(true));
        }
	}

	void FSurface::ApplyPendingFocus()
	{
        Ref<FWidget> nextFocus = m_NextFocusWidget.Lock();
        Ref<FWidget> curFocus  = m_CurFocusedWidget.Lock();

        if (nextFocus == curFocus)
            return;

        NotifyFocusChanged(curFocus, false, nextFocus);
        NotifyFocusChanged(nextFocus, true, nextFocus);

        m_CurFocusedWidget = nextFocus;
	}

	void FSurface::ResetInputState()
	{
		// State is cleared before notifying widgets, so a handler that removes or
		// shuts down this surface again cannot recurse.
		Ref<FWidget> focusedWidget = m_CurFocusedWidget.Lock();
		const bool hadCursorOverride = m_CapturedWidgetCursorOverride;

		m_PressedWidgetPerButton.fill(nullptr);
		m_CapturedWidget = nullptr;
		m_CapturedWidgetCursorOverride = false;
		m_CurFocusedWidget = nullptr;
		m_NextFocusWidget = nullptr;

		if (Ref<FApplicationInstance> application = GetApplication())
		{
			if (hadCursorOverride)
				application->PopCursorOverride();
		}

        OnMouseLeftSurface();

		NotifyFocusChanged(focusedWidget, false, nullptr);
	}

	bool FSurface::Initialize()
	{
		Ref<FApplicationInstance> application = GetApplication();
		FUSION_ASSERT(application.IsValid(), "Application Instance not found!");

		m_RenderCapabilities = application->GetRenderCapabilities();

		m_LayerTree = NewObject<FLayerTree>(this);

		m_RootWidget = NewObject<FSurfaceRoot>(this);
		m_RootWidget->SetParentSurfaceRecursive(this);
		m_RootWidget->UpdateBoundaryFlags();
		m_RootWidget->MarkLayoutDirty();
		m_RootWidget->MarkPaintDirty();

		return true;
	}

	void FSurface::Shutdown()
	{
        auto children = m_ChildSurfaces;
        for (auto childSurface : children)
        {
            childSurface->Shutdown();
        }

		Ref<FApplicationInstance> application = GetApplication();
		FUSION_ASSERT(application.IsValid(), "Application Instance not found!");

		ResetInputState();

		if (m_RenderTarget.IsValid())
		{
			application->ReleaseRenderTarget(m_RenderTarget);
            m_RenderTarget = {};
		}

		// These hold strong refs to widgets, so they would keep the old tree alive.
		m_PendingLayoutRoots.Clear();
		m_PendingLayoutRootIds.Clear();

		if (m_RootWidget)
		{
			// Content held elsewhere outlives the root, and must not keep pointing at this surface.
			m_RootWidget->SetParentSurfaceRecursive(nullptr);
			DetachSubobject(m_RootWidget);
			m_RootWidget = nullptr;
		}

		if (m_LayerTree)
		{
			DetachSubobject(m_LayerTree);
			m_LayerTree = nullptr;
		}
	}

	void FSurface::TickSurface()
	{
		if (!m_RootWidget)
			return;

		Ref<FApplicationInstance> application = GetApplication();
		if (!application)
			return;

		ZoneScoped;

		// - Layout -

		THashSet<FWidget*> pendingSet;
		for (auto& root : m_PendingLayoutRoots)
			pendingSet.Add(root.Get());

		// Remove any root whose ancestor is also pending
		m_PendingLayoutRoots.RemoveAll([&](Ref<FWidget> root)
			{
				Ref<FWidget> ancestor = root->GetParentWidget();
				while (ancestor != nullptr)
				{
					if (pendingSet.Contains(ancestor.Get()))
					{
						m_PendingLayoutRootIds.Remove(root->GetUuid());
						return true;
					}
					ancestor = ancestor->GetParentWidget();
				}
				return false;
			});

		for (int i = (int)m_PendingLayoutRoots.Size() - 1; i >= 0; i--)
		{
			Ref<FWidget> root = m_PendingLayoutRoots[i];
			m_PendingLayoutRoots.RemoveAt(i);
			if (!root)
				continue;

			m_PendingLayoutRootIds.Remove(root->GetUuid());

			if (root->IsFaulted())
				continue;

			FVec2 availableSize = GetAvailableSize();
			if (Ref<FWidget> parentWidget = root->GetParentWidget())
			{
				availableSize.x = FMath::Max(0.0f, parentWidget->GetLayoutSize().x - parentWidget->Padding().left - parentWidget->Padding().right);
				availableSize.y = FMath::Max(0.0f, parentWidget->GetLayoutSize().y - parentWidget->Padding().top - parentWidget->Padding().bottom);
			}

			root->MeasureContent(availableSize);
			root->ArrangeContent(availableSize);
		}

		// - Layer Tree Sync -

		m_LayerTree->DoSyncIfNeeded(m_RootWidget.Get());

		// - Paint -

		m_LayerTree->DoPaintIfNeeded();

        // - Tick Children -

        auto childSurfaces = m_ChildSurfaces;

        for (Ref<FSurface> childSurface : childSurfaces)
        {
            // An earlier sibling's tick may have removed this one.
            if (childSurface->GetParentSurface().Get() == this)
                childSurface->TickSurface();
        }

		// - Composite -

        if (m_RenderTarget.IsValid() && m_NeedsComposite)
		{
            m_NeedsComposite = false;

            IPtr<FRenderSnapshot> snapshot = new FRenderSnapshot();

            CompositeSurface(snapshot);

            snapshot->viewData.PixelResolution = m_PixelSize;
            snapshot->viewData.ProjectionMatrix = FMat4::OrthographicProjection(
                0, m_AvailableSize.x,
                0, m_AvailableSize.y,
                -1.0f, 1.0f
            );
            snapshot->viewData.ViewMatrix = FMat4::Identity();
            snapshot->viewData.ViewProjectionMatrix = snapshot->viewData.ProjectionMatrix * snapshot->viewData.ViewMatrix;

			application->SubmitSnapshot(m_RenderTarget, snapshot);
		}
	}

	static void MarkPaintDirtyRecursively(FWidget& widget)
	{
		widget.MarkPaintDirty();

		for (int i = 0; i < widget.GetChildCount(); i++)
		{
			if (Ref<FWidget> child = widget.GetChildAt(i))
				MarkPaintDirtyRecursively(*child);
		}
	}

	void FSurface::SetDpiScale(f32 scale)
	{
		// Zero if the platform can't tell.
		if (scale <= 0.0f || scale == m_DpiScale)
			return;

		m_DpiScale = scale;

		// Every layer, because painting uses the scale and the layout may not change.
		if (m_RootWidget)
			MarkPaintDirtyRecursively(*m_RootWidget);

		for (const Ref<FSurface>& child : m_ChildSurfaces)
		{
			if (!child->IsNativeSurface())
				child->SetDpiScale(scale);
		}
	}

	void FSurface::OnSurfaceResize()
	{
		MarkRootLayoutDirty();
	}

	void FSurface::Close()
	{
        if (m_bIsClosing)
            return;

        Ref<FApplicationInstance> application = GetApplication();
        if (!application)
            return; // Never added, so there is nothing to clean up.

        m_bIsClosing = true;
        application->m_SurfacesToClose.Add(this);
	}

	bool FSurface::IsClosing() const
	{
        if (m_bIsClosing)
            return true;

        Ref<FSurface> parent = GetParentSurface();
        return parent.IsValid() && parent->IsClosing();
	}

	void FSurface::FinishClose()
	{
        Ref<FSurface> self = this; // Removing it below may release the last reference.

        m_bIsClosing = true;

        auto children = m_ChildSurfaces;
        for (Ref<FSurface> child : children)
        {
            child->FinishClose();
        }

        Ref<FApplicationInstance> application = GetApplication();

        if (IsNativeSurface() && application)
        {
            // FApplicationInstance::OnWindowDestroyed() shuts this surface down.
            application->GetPlatformBackend()->DestroyWindow(GetWindowHandle());
        }
        else
        {
            Shutdown();
        }

        if (Ref<FSurface> parent = GetParentSurface())
        {
            parent->RemoveChildSurface(self);
        }
	}

	void FSurface::SetOwningWidget(Ref<FWidget> widget)
	{
		if (!m_RootWidget)
		{
			if (widget)
				FUSION_LOG_ERROR("Surface", "SetOwningWidget() ignored on surface [{}]: call Initialize() first.", GetName());
			return;
		}

		if (m_RootWidget->Child() == widget)
			return;

		if (!widget)
		{
			if (Ref<FWidget> content = m_RootWidget->Child())
			{
				m_RootWidget->DetachChild(content);
			}
			return;
		}

		m_RootWidget->Child(*widget);

        RefreshStyleRecursively();
	}

	void FSurface::SetOwningWidget(FWidget& widget)
	{
        SetOwningWidget(Ref<FWidget>(&widget));
	}

	void FSurface::AddPendingLayoutRoot(Ref<FWidget> layoutRoot)
	{
		if (!layoutRoot)
			return;

		if (m_PendingLayoutRootIds.Contains(layoutRoot->GetUuid()))
			return;

		m_PendingLayoutRoots.Add(layoutRoot);
		m_PendingLayoutRootIds.Add(layoutRoot->GetUuid());
	}

	void FSurface::MarkRootLayoutDirty()
	{
		if (!m_RootWidget)
			return;

		AddPendingLayoutRoot(m_RootWidget);

		m_RootWidget->MarkLayoutDirty();
		m_RootWidget->MarkPaintDirty();
	}

	void FSurface::MarkCompositeNeeded()
	{
		m_NeedsComposite = true;

		// Without a render target, this is drawn as part of the parent.
		if (Ref<FSurface> parent = GetParentSurface(); parent.IsValid() && !HasRenderTarget())
			parent->MarkCompositeNeeded();
	}

	void FSurface::MarkLayerTreeSyncNeeded()
	{
		if (m_LayerTree)
			m_LayerTree->MarkSyncNeeded();

		MarkCompositeNeeded();
	}

	static void WarnIfClipsTooDeep(const FRenderSnapshot& snapshot, SizeT clipBase, SizeT clipCount, FLayer& layer)
	{
		static bool warned = false;
		if (warned || clipCount <= (SizeT)kMaxClipDepth)
			return;

		for (SizeT i = 0; i < clipCount; i++)
		{
			int depth = 0;
			for (int clip = (int)i; clip >= 0; clip = snapshot.clipRectArray[clipBase + clip].parentClipIndex)
				depth++;

			if (depth > kMaxClipDepth)
			{
				Ref<FWidget> widget = layer.GetOwningWidget();
				FUSION_LOG_WARNING("Surface", "Clips are nested more than {} deep in the layer of widget [{}]. The outermost ones are ignored, so content may draw outside them.",
					kMaxClipDepth, widget ? widget->GetClassName() : FName());
				warned = true;
				return;
			}
		}
	}

	void FSurface::CompositeLayer(IPtr<FRenderSnapshot> snapshot, Ref<FLayer> layer, int layerIndex, FMat4 surfaceTransform,
		const TArray<FUIClipRect>& inheritedClips, f32 inheritedOpacity)
	{
		ZoneScoped;

		FUIDrawList* drawList = layer->GetDrawList();

		snapshot->vertexSplits.Insert({ .StartOffset = snapshot->vertexArray.ByteSize(), .ByteSize = drawList->vertexArray.ByteSize() });
		snapshot->vertexArray.InsertRange(drawList->vertexArray.Data(), (int)drawList->vertexArray.Size());

		snapshot->indexSplits.Insert({ .StartOffset = snapshot->indexArray.ByteSize(), .ByteSize = drawList->indexArray.ByteSize() });
		snapshot->indexArray.InsertRange(drawList->indexArray.Data(), (int)drawList->indexArray.Size());

		snapshot->drawItemSplits.Insert({ .StartOffset = snapshot->drawItemArray.ByteSize(), .ByteSize = drawList->drawItemArray.ByteSize() });
		snapshot->drawItemArray.InsertRange(drawList->drawItemArray.Data(), (int)drawList->drawItemArray.Size());

		snapshot->drawCmdSplits.Insert({ .StartOffset = snapshot->drawCmdArray.ByteSize(), .ByteSize = drawList->drawCmdArray.ByteSize() });
		snapshot->drawCmdArray.InsertRange(drawList->drawCmdArray.Data(), (int)drawList->drawCmdArray.Size());

		const SizeT clipBase = snapshot->clipRectArray.Size();
		const int ownClipCount = (int)drawList->clipRectArray.Size();
		const int inheritedClipCount = (int)inheritedClips.Size();
		const int inheritedClipIndex = inheritedClipCount > 0 ? ownClipCount : kClipIndexNone;

		snapshot->clipRectArray.InsertRange(drawList->clipRectArray.Data(), ownClipCount);

		// Edit the snapshot, not the draw list: the parent's clips can change without this layer repainting.
		if (inheritedClipCount > 0)
		{
			for (int i = 0; i < ownClipCount; i++)
			{
				FUIClipRect& clip = snapshot->clipRectArray[clipBase + i];
				if (clip.parentClipIndex == kClipIndexInherit)
					clip.parentClipIndex = inheritedClipIndex;
			}

			for (int i = 0; i < inheritedClipCount; i++)
			{
				FUIClipRect clip = inheritedClips[i];
				clip.parentClipIndex = i + 1 < inheritedClipCount ? inheritedClipIndex + i + 1 : kClipIndexNone;
				snapshot->clipRectArray.Insert(clip);
			}

			const SizeT drawItemBase = snapshot->drawItemSplits.Last().StartOffset / sizeof(FUIDrawItem);
			for (SizeT i = drawItemBase; i < snapshot->drawItemArray.Size(); i++)
			{
				FUIDrawItem& drawItem = snapshot->drawItemArray[i];
				if (drawItem.clipRectIndex == kClipIndexInherit)
					drawItem.clipRectIndex = inheritedClipIndex;
			}
		}

		const SizeT clipCount = snapshot->clipRectArray.Size() - clipBase;
		snapshot->clipRectSplits.Insert({ .StartOffset = clipBase * sizeof(FUIClipRect), .ByteSize = clipCount * sizeof(FUIClipRect) });

		WarnIfClipsTooDeep(*snapshot, clipBase, clipCount, *layer);

		snapshot->gradientStopSplits.Insert({ .StartOffset = snapshot->gradientStopArray.ByteSize(), .ByteSize = drawList->gradientStopArray.ByteSize() });
		snapshot->gradientStopArray.InsertRange(drawList->gradientStopArray.Data(), (int)drawList->gradientStopArray.Size());
		

		u32 drawCmdSplitCount = layer->GetSplitPointCount();

		SizeT cmdBase = snapshot->drawCmdSplits.Last().StartOffset / sizeof(FUIDrawCmd);
		SizeT prevSplit = 0;

		FMat4 layerGlobalMatrix = layer->GetGlobalTransform().ToMat4();

		Ref<FWidget> owner = layer->GetOwningWidget();
		const f32 opacity = inheritedOpacity * (owner ? owner->Opacity() : 1.0f);

		snapshot->layerDataArray.Insert({ .Transform = surfaceTransform * layerGlobalMatrix, .Opacity = opacity });

		for (u32 i = 0; i < drawCmdSplitCount; i++)
		{
			const FLayerSplitPoint& splitPoint = layer->GetSplitPoint(i);
			SizeT sp = splitPoint.DrawCmdIndex;

			FUIRenderPass rp1 = {
				//.renderTarget = nullptr,
				.LayerIndex = (SizeT)layerIndex,
				.DrawCmdStartIndex = cmdBase + prevSplit,
				.DrawCmdCount = sp - prevSplit   // excludes the placeholder at sp
			};

			if (rp1.DrawCmdCount > 0)
			{
				// Emit render pass for this layer's cmds before the split point
				snapshot->renderPassArray.Insert(rp1);

				prevSplit = sp; // There is no "dummy" draw command for split points.
			}

			TArray<FUIClipRect> childClips;
			const FMat4 childToLayer = splitPoint.ChildLayer->GetTransformInParentSpace().ToMat4();

			int clipIndex = splitPoint.ClipIndex == kClipIndexInherit ? inheritedClipIndex : splitPoint.ClipIndex;
			while (clipIndex >= 0)
			{
				FUIClipRect clip = snapshot->clipRectArray[clipBase + clipIndex];
				clipIndex = clip.parentClipIndex;

				clip.clipInverseTransform = clip.clipInverseTransform * childToLayer;
				childClips.Add(clip);
			}

			// Child's index in the split arrays = current count before it inserts
			CompositeLayer(snapshot, splitPoint.ChildLayer, (int)snapshot->vertexSplits.Size(), surfaceTransform, childClips, opacity);
		}

		FUIRenderPass rp2 = {
			//.renderTarget = nullptr,
			.LayerIndex = (SizeT)layerIndex,
			.DrawCmdStartIndex = cmdBase + prevSplit,
			.DrawCmdCount = snapshot->drawCmdSplits[layerIndex].ByteSize / sizeof(FUIDrawCmd) - prevSplit
		};

		if (rp2.DrawCmdCount == 0)
			return;

		// Final segment after the last split (or the whole thing if no splits)
		snapshot->renderPassArray.Insert(rp2);
	}

	void FSurface::CompositeSurface(IPtr<FRenderSnapshot> snapshot, FMat4 surfaceTransform)
	{
        if (!snapshot || m_LayerTree.IsNull() || m_LayerTree->GetRootLayer().IsNull())
            return;

        CompositeLayer(snapshot, m_LayerTree->GetRootLayer(), (int)snapshot->vertexSplits.Size(), surfaceTransform);

        for (Ref<FSurface> child : m_ChildSurfaces)
        {
	        if (child->HasRenderTarget())
                continue;

            child->CompositeSurface(snapshot, surfaceTransform * FMat4::Translation(child->GetPositionInParent()));
        }
	}

	void FSurface::RefreshStyleRecursively(Ref<FWidget> widget)
	{
        if (widget == nullptr)
            widget = m_RootWidget;

        if (widget == nullptr)
            return;

        widget->RefreshStyleRecursively();

        auto children = m_ChildSurfaces;

        for (Ref<FSurface> childSurface : children)
        {
            childSurface->RefreshStyleRecursively();
        }
	}

	void FSurface::UpdateCursor(Ref<FWidget> hoveredWidget, FVec2 surfaceMousePos)
	{
        FCursor resolved = FCursor::System(ESystemCursor::Arrow); // default fallback cursor

        Ref<FWidget> current = hoveredWidget;

        // Walk up from hovered widget until a non-Inherited cursor is found
        while (current != nullptr)
        {
            FVec2 localPos = current->GetGlobalTransform().Inverse().TransformPoint(surfaceMousePos);
            FCursor c = current->GetActiveCursorAt(localPos);
            if (!c.IsInherited())
            {
                resolved = c;
                break;
            }
            current = current->GetParentWidget();
        }

        GetApplication()->SetActiveCursor(resolved);
	}
} // namespace Fusion
