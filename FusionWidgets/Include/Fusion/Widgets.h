#pragma once

#include <Fusion/Core.h>
#include <Fusion/Platform.h>

#include <Fusion/Renderer.h>

#include <freetype/config/ftconfig.h>
#include <freetype/freetype.h>

#include "Macros.h"

// Application
#include "Application/Cursor.h"
#include "Application/ApplicationInstance.h"
#include "Application/PopupManager.h"
#include "Application/Application.h"

// Event
#include "Event/Event.h"

// Layer
#include "Layer/Layer.h"
#include "Layer/LayerTree.h"

// Layout
#include "Layout/LayoutTypes.h"

// Style
#include "Style/Shape.h"
#include "Style/Gradient.h"
#include "Style/Pen.h"
#include "Style/Brush.h"
#include "Style/Font.h"
#include "Style/StyleState.h"
#include "Style/EasingCurve.h"
#include "Style/Transition.h"
#include "Style/Style.h"
#include "Style/StyleProperty.h"
#include "Style/ThemeVariable.h"
#include "Style/Theme.h"
#include "Style/FusionCSS.h"

// Themes
#include "Themes/HeliumTheme.h"
#include "Themes/HeliumLightTheme.h"
#include "Themes/HeliumDarkTheme.h"

// Text Rendering
#include "Font/FontAtlas.h"

// Image Rendering
#include "Image/ImageAtlas.h"

// Timer
#include "Timer/Timer.h"

// Animation
#include "Animation/Animatable.h"
#include "Animation/Animation.h"
#include "Animation/TweenAnimation.h"
#include "Animation/SpringAnimation.h"
#include "Animation/AnimateBuilder.h"

// Painting
#include "Painting/Painter.h"

// Text
#include "Text/LineBuffer.h"
#include "Text/TextDocument.h"
#include "Text/TextLayout.h"
#include "Text/TextRenderer.h"
#include "Text/TextEditController.h"

// Surface
#include "Surface/Surface.h"
#include "Surface/NativeSurface.h"
#include "Surface/OverlaySurface.h"

// Widgets
#include "Widget/Widget.h"
#include "Widget/SlottedWidget.h"
#include "Widget/CompoundWidget.h"
#include "Widget/DecoratedWidget.h"
#include "Widget/DecoratedBox.h"
#include "Widget/ContainerWidget.h"
#include "Widget/Popup/Popup.h"
#include "Widget/SurfaceRoot.h"
#include "Widget/Layout/StackBox.h"
#include "Widget/Label.h"
#include "Widget/ImageBox.h"
#include "Widget/Input/Button.h"
#include "Widget/Input/CheckBox.h"
#include "Widget/Input/ComboBox.h"
#include "Widget/Input/LabeledCheckBox.h"
#include "Widget/Input/ListBox.h"
#include "Widget/Window/TitleBar.h"
#include "Widget/Window/Window.h"
#include "Widget/Input/RadioButton.h"
#include "Widget/Input/RadioGroup.h"
#include "Widget/Input/LabeledRadioButton.h"
#include "Widget/Input/TextButton.h"
#include "Widget/Input/TextInput.h"
#include "Widget/Input/TextEditor.h"
#include "Widget/Layout/ScrollBox.h"
#include "Widget/Layout/SplitBox.h"
#include "Widget/Layout/ExpanderBox.h"

#include "Widget/Menu/MenuItem.h"
#include "Widget/Menu/MenuSection.h"
#include "Widget/Menu/Menu.h"

// Model
#include "Model/ItemModel.h"
#include "Model/ItemSelectionModel.h"

// Item View
#include "Widget/ItemView/ItemViewDelegate.h"
#include "Widget/ItemView/ItemView.h"
#include "Widget/ItemView/TreeView/TreeViewHeader.h"
#include "Widget/ItemView/TreeView/TreeViewContent.h"
#include "Widget/ItemView/TreeView/TreeViewRow.h"
#include "Widget/ItemView/TreeView/TreeView.h"


