#include <Fusion/Core.h>
#include <Fusion/Widgets.h>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

using namespace Fusion;

class TreeModel : public FItemModel
{
    FUSION_CLASS(TreeModel, FItemModel)
public:

    struct Node
    {
        FName  Name;
        bool   bIsFile = false;
        Node*  Parent  = nullptr;
        std::vector<std::unique_ptr<Node>> Children;

        Node* AddChild(FName name, bool isFile)
        {
            auto child    = std::make_unique<Node>();
            child->Name   = name;
            child->bIsFile = isFile;
            child->Parent = this;
            return Children.emplace_back(std::move(child)).get();
        }
    };

    Node rootNode{};

    TreeModel()
    {
        rootNode.Name = "Project";

        // Source/
        auto* src = rootNode.AddChild("Source", false);
        src->AddChild("Main.cpp",    true);
        src->AddChild("App.cpp",     true);
        src->AddChild("App.h",       true);
        src->AddChild("AppConfig.h", true);

        auto* core = src->AddChild("Core", false);
            core->AddChild("Engine.cpp",    true);
            core->AddChild("Engine.h",      true);
            core->AddChild("Types.h",       true);
            core->AddChild("Defines.h",     true);
            core->AddChild("Assert.h",      true);
            auto* math = core->AddChild("Math", false);
                math->AddChild("Vec2.h",    true);
                math->AddChild("Vec3.h",    true);
                math->AddChild("Vec4.h",    true);
                math->AddChild("Mat4.h",    true);
                math->AddChild("MathUtil.h",true);

        auto* renderer = src->AddChild("Renderer", false);
            renderer->AddChild("Renderer.cpp",      true);
            renderer->AddChild("Renderer.h",        true);
            renderer->AddChild("RenderPass.cpp",    true);
            renderer->AddChild("RenderPass.h",      true);
            renderer->AddChild("RenderGraph.cpp",   true);
            renderer->AddChild("RenderGraph.h",     true);
            auto* rhi = renderer->AddChild("RHI", false);
                rhi->AddChild("Buffer.h",       true);
                rhi->AddChild("Texture.h",      true);
                rhi->AddChild("Pipeline.h",     true);
                rhi->AddChild("CommandList.h",  true);
                rhi->AddChild("VulkanRHI.cpp",  true);
                rhi->AddChild("VulkanRHI.h",    true);

        auto* ui = src->AddChild("UI", false);
            ui->AddChild("Widget.h",        true);
            ui->AddChild("Button.cpp",      true);
            ui->AddChild("Button.h",        true);
            ui->AddChild("Panel.cpp",       true);
            ui->AddChild("Panel.h",         true);
            auto* uiLayouts = ui->AddChild("Layouts", false);
                uiLayouts->AddChild("StackLayout.h",  true);
                uiLayouts->AddChild("GridLayout.h",   true);
                uiLayouts->AddChild("FlexLayout.h",   true);

        auto* platform = src->AddChild("Platform", false);
            platform->AddChild("Platform.h",         true);
            auto* win = platform->AddChild("Windows", false);
                win->AddChild("WinPlatform.cpp", true);
                win->AddChild("WinPlatform.h",   true);
                win->AddChild("WinWindow.cpp",   true);
            auto* mac = platform->AddChild("Mac", false);
                mac->AddChild("MacPlatform.mm",  true);
                mac->AddChild("MacPlatform.h",   true);
                mac->AddChild("MacWindow.mm",    true);

        // Assets/
        auto* assets = rootNode.AddChild("Assets", false);
        auto* textures = assets->AddChild("Textures", false);
            textures->AddChild("logo.png",          true);
            textures->AddChild("background.jpg",    true);
            textures->AddChild("icons.png",         true);
            textures->AddChild("splash.png",        true);
            auto* ui_tex = textures->AddChild("UI", false);
                ui_tex->AddChild("button_normal.png",  true);
                ui_tex->AddChild("button_hover.png",   true);
                ui_tex->AddChild("button_pressed.png", true);
                ui_tex->AddChild("panel_bg.png",       true);

        auto* shaders = assets->AddChild("Shaders", false);
            shaders->AddChild("vertex.glsl",      true);
            shaders->AddChild("fragment.glsl",    true);
            shaders->AddChild("compute.glsl",     true);
            shaders->AddChild("shadow.glsl",      true);
            shaders->AddChild("post_process.glsl",true);
            auto* includes = shaders->AddChild("Include", false);
                includes->AddChild("common.glsl",   true);
                includes->AddChild("lighting.glsl", true);
                includes->AddChild("pbr.glsl",      true);

        auto* fonts = assets->AddChild("Fonts", false);
            fonts->AddChild("Inter-Regular.ttf",    true);
            fonts->AddChild("Inter-Bold.ttf",       true);
            fonts->AddChild("Inter-Italic.ttf",     true);
            fonts->AddChild("Mono-Regular.ttf",     true);

        auto* audio = assets->AddChild("Audio", false);
            audio->AddChild("click.wav",     true);
            audio->AddChild("hover.wav",     true);
            audio->AddChild("ambient.ogg",   true);

        // Config/
        auto* config = rootNode.AddChild("Config", false);
            config->AddChild("engine.ini",   true);
            config->AddChild("editor.ini",   true);
            config->AddChild("input.ini",    true);
            config->AddChild("render.ini",   true);

        // Docs/
        auto* docs = rootNode.AddChild("Docs", false);
        docs->AddChild("README.md",         true);
        docs->AddChild("CHANGELOG.md",      true);
        docs->AddChild("API.md",            true);
        docs->AddChild("CONTRIBUTING.md",   true);
        docs->AddChild("ARCHITECTURE.md",   true);
        auto* guides = docs->AddChild("Guides", false);
            guides->AddChild("GettingStarted.md", true);
            guides->AddChild("Rendering.md",      true);
            guides->AddChild("UISystem.md",       true);

        // Tests/
        auto* tests = rootNode.AddChild("Tests", false);
            auto* unit = tests->AddChild("Unit", false);
                unit->AddChild("MathTests.cpp",     true);
                unit->AddChild("RenderTests.cpp",   true);
                unit->AddChild("UITests.cpp",       true);
            auto* integration = tests->AddChild("Integration", false);
                integration->AddChild("SceneTests.cpp",    true);
                integration->AddChild("PlatformTests.cpp", true);

        rootNode.AddChild("CMakeLists.txt", true);
        rootNode.AddChild("CMakePresets.json", true);
        rootNode.AddChild(".gitignore",     true);
        rootNode.AddChild(".clang-format",  true);
        rootNode.AddChild("vcpkg.json",     true);
    }

    u32 GetColumnCount([[maybe_unused]] const FModelIndex& parent) override
    {
        return 2; // Name, Type
    }

    bool HasHeader() const override
    {
        return true;
    }

    FVariant GetHeaderItemData(u32 column) override
    {
        if (column == 0)
            return "Name";
        return "Type";
    }

    u32 GetRowCount(const FModelIndex& parent) override
    {
        Node* node = parent.IsValid() ? static_cast<Node*>(parent.InternalPtr()) : &rootNode;
        return node ? (u32)node->Children.size() : 0;
    }

    FModelIndex GetIndex(u32 row, u32 column, const FModelIndex& parent) override
    {
        Node* node = parent.IsValid() ? static_cast<Node*>(parent.InternalPtr()) : &rootNode;
        if (!node || row >= (u32)node->Children.size())
            return {};
        return CreateIndex(row, column, 0, node->Children[row].get());
    }

    FModelIndex GetParent(const FModelIndex& index) override
    {
        if (!index.IsValid())
            return {};

        Node* node   = static_cast<Node*>(index.InternalPtr());
        Node* parent = node ? node->Parent : nullptr;

        // Root-level nodes have rootNode as parent — return invalid (no parent)
        if (!parent || parent == &rootNode)
            return {};

        // Find the row of parent inside grandparent's children
        Node* grandparent = parent->Parent ? parent->Parent : &rootNode;
        for (u32 i = 0; i < (u32)grandparent->Children.size(); i++)
        {
            if (grandparent->Children[i].get() == parent)
                return CreateIndex(i, 0, 0, parent);
        }

        return {};
    }

    FVariant GetItemData(const FModelIndex& index, EItemRole role) override
    {
        if (!index.IsValid())
            return {};

        Node* node = static_cast<Node*>(index.InternalPtr());
        if (!node)
            return {};

        if (index.Column() == 0)
        {
            switch (role)
            {
            case EItemRole::Content:
                return node->Name.ToString();
            case EItemRole::Icon:
                return node->bIsFile ? "embed:/Icons/File.png" : "embed:/Icons/Folder.png";
            }

            return {};
        }

        if (role != EItemRole::Content)
            return {};

        return node->bIsFile ? "File" : "Folder";
    }

    bool HasIcons(u32 column) override
    {
        return column == 0;
    }
};

static bool isDarkTheme = true;
static void SetDarkTheme(Ref<FApplicationInstance> app);
static void SetLightTheme(Ref<FApplicationInstance> app);

class SampleWindow : public FWindow
{
	FUSION_WIDGET(SampleWindow, FWindow)
public:

	void Construct() override
	{
		Super::Construct();

		Name("TreeView Samples");
	    WindowTitle("TreeView Samples");

	    m_TreeModel = NewObject<TreeModel>(this);

		Content(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.HAlign(EHAlign::Fill)
			.VAlign(EVAlign::Fill)
			.Spacing(10)
			.Name("RootStack")
			(
				FNew(FHorizontalStack)
				.ContentHAlign(EHAlign::Center)
				.ContentVAlign(EVAlign::Center)
				.Spacing(10)
				.ClipContent(true)
				.Name("hstack")
				(
					FNew(FTextButton)
					.FillRatio(1.0f)
					.Style("Button.Accent")
					.Text("Primary")
					.OnClick([this]
					{
					}),

					FNew(FTextButton)
					.FillRatio(1.0f)
					.Text("Secondary")
					.OnClick([this]
					{
					}),

					FNew(FTextButton)
					.FillRatio(1.0f)
					.Style("Button.Destructive")
					.Text("Destructive")
					.OnClick([this]
					{
					}),

					FNew(FTextInput)
					.Placeholder("Type here...")
					.FillRatio(1.0f)
					.OnTextChanged([this]([[maybe_unused]] const FString& text)
					{
					}),

                    FNew(FComboBox)
                    .Options({ "Light", "Dark" })
                    .SelectedItemIndex(isDarkTheme ? 1 : 0)
                    .OnSelectionChanged([this] (int index)
                    {
                        if (index == 0)
                            SetLightTheme(GetApplication());
                        else
                            SetDarkTheme(GetApplication());
                    })
				),

				FNew(FSplitBox)
				.Direction(EStackDirection::Horizontal)
				.ContentHAlign(EHAlign::Fill)
				.ContentVAlign(EVAlign::Fill)
				.HAlign(EHAlign::Fill)
				.FillRatio(1.0f)
				(
					FNew(FTreeView)
					.CanResizeColumns(true)
					.Model(m_TreeModel)
					.SelectionMode(FItemView::ExtendedSelection)
					.FillRatio(2.0f)
					.MinWidth(200)
					.ForcePaintBoundary(true),

					FNew(FDecoratedBox)
					.Style("SidePanel")
					.FillRatio(1.0f)
					.MinWidth(100)
					.Child(
						FNew(FLabel)
						.Text("Side panel")
						.HAlign(EHAlign::Center)
						.VAlign(EVAlign::Center)
					)
				)
			)
		);
	}

	SampleWindow()
	{
	}

    Ref<TreeModel> m_TreeModel;
};

class TreeSampleLightTheme : public FHeliumLightTheme
{
    FUSION_CLASS(TreeSampleLightTheme, FHeliumLightTheme)
public:

    void InitStyles() override
    {
        Super::InitStyles();

        MergeStyleSheet(FUSION_STYLE_SHEET
            {
                FUSION_STYLE(SampleWindow, "SampleWindow", Background, Padding)
                {
                    Background = theme->Get(PanelColor);
                    Padding = FMargin(10, 10, 10, 10);
                }

                FUSION_STYLE(FDecoratedBox, "SidePanel", Background)
                {
                    Background = theme->Get(HeaderColor);
                }
            });
    }
};

// The window has no panels, so it gets their color itself.
class TreeSampleDarkTheme : public FHeliumDarkTheme
{
	FUSION_CLASS(TreeSampleDarkTheme, FHeliumDarkTheme)
public:

	void InitStyles() override
	{
		Super::InitStyles();

		MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(SampleWindow, "SampleWindow", Background, Padding)
			{
				Background = theme->Get(PanelColor);
				Padding    = FMargin(10, 10, 10, 10);
			}

			FUSION_STYLE(FDecoratedBox, "SidePanel", Background)
			{
				Background = theme->Get(HeaderColor);
			}
		});
	}
};

static void SetDarkTheme(Ref<FApplicationInstance> app)
{
    if (isDarkTheme)
        return;

    isDarkTheme = true;
    app->SetRootTheme(NewObject<TreeSampleDarkTheme>(nullptr));
}

static void SetLightTheme(Ref<FApplicationInstance> app)
{
    if (!isDarkTheme)
        return;

    isDarkTheme = false;
    app->SetRootTheme(NewObject<TreeSampleLightTheme>(nullptr));
}

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	app.SetTheme<TreeSampleDarkTheme>();

	app.CreateMainWindow<SampleWindow>();

    app.SetDefaultWindowConfig({
        .Maximised = false,
        .Fullscreen = false,
        .Resizable = true,
        .Hidden = false,
        .TitleBarStyle = ETitleBarStyle::Default,
        .OpenCentered = true,
        .WindowFlags = EPlatformWindowFlags::None
    });

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(800, 600);
#else
	app.SetInitialWindowSize(1400, 1200);
#endif

	return app.Run();
}

