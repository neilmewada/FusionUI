
// The structs and enums here must match UIDrawData.h, and _LayerData must match FUILayerData in RenderSnapshot.h.

static const uint MAX_CLIP_RECT_DEPTH = 8;

// = Data Structures =

enum class EUIShaderType : uint
{
    SolidColor = 0,
    Texture,
    LinearGradient,
    RadialGradient,
    ConicGradient,
    SDFText,
    Custom
};

enum class EUIDrawItemFlags : uint
{
    None = 0,
    TextureTileX = 1 << 0,
    TextureTileY = 1 << 1,
    ImageFitCover = 1 << 2,
    ImageFitContain = 1 << 3,
};

struct FUIDrawItem
{
    EUIShaderType shaderType;
    uint textureIndex;
    uint samplerIndex;
    EUIDrawItemFlags drawItemFlags;

    int clipRectIndex;
    int gradientStartIndex;
    int gradientStopCount;
    uint userFlags;

    // Everything below is only read by the shader type named above it.

    // = Texture =
    float2 imageUVMin;       // where the image is in the texture atlas
    float2 imageUVMax;
    float2 imageFitOffset;   // where one copy of the image is in the shape (0 to 1)
    float2 imageFitSize;

    // = Gradients =
    float2 gradientCenter;   // radial and conic
    float2 gradientRectSize; // conic: the shape's size
    float gradientAngle;     // linear: direction, conic: start angle
    float gradientRadius;    // radial
    float gradientOffset;    // linear: moves the colors along, only pens have one
    float gradientStart;     // linear: not used by the shader yet
    float gradientEnd;       // linear: not used by the shader yet

    // = SDFText =
    float fontPixelRange;    // how many atlas pixels the distance field covers
    float fontAtlasSize;

    float _pad;              // customData starts at a multiple of 16 bytes

    // = Custom =
    float customData[32];    // not used yet
};

struct FUIClipRect
{
    float4x4 clipInverseTransform; // clip-owner layer-local → clip-local
    float4 cornerRadii;            // topLeft, topRight, bottomRight, bottomLeft
    float2 clipHalfSize;
    int parentClipIndex;           // -1 = no parent (root clip)
    int _pad;
};

struct FUIGradientStop
{
    uint packedColor;
    float position;
};

// --------------------------------------------------------------
// [[vk::binding(binding, set)]]: FVulkanRenderBackend has the same numbers.

// = Per Application Resources =

[[vk::binding(1, 0)]]
Texture2DArray<float4> _TextureArray;

[[vk::binding(2, 0)]]
Texture2DArray<float> _FontAtlas;

[[vk::binding(3, 0)]]
SamplerState _Sampler;

// = Per Surface Resources =

[[vk::binding(0, 1)]]
cbuffer _ViewData
{
    float4x4 _ViewMatrix;
    float4x4 _ViewProjectionMatrix;
    float4x4 _ProjectionMatrix;
    float4   _ViewPosition;
    float2   _PixelResolution;
};

// = Per Layer Data =

[[vk::binding(0, 2)]]
cbuffer _LayerData
{
    float4x4 _LayerTransform;
    float    _LayerOpacity;
};

// = Per Layer Draw Items =

[[vk::binding(0, 3)]]
StructuredBuffer<FUIDrawItem> _DrawItems;

[[vk::binding(1, 3)]]
StructuredBuffer<FUIClipRect> _ClipRects;

[[vk::binding(2, 3)]]
StructuredBuffer<FUIGradientStop> _GradientStops;

// ---------------------------------------------------------
// - Utility Functions -

//! Distance from p to the edge of a rounded rectangle around (0, 0). Negative inside.
float SDFRoundedRect(float2 p, float2 halfSize, float4 radii)
{
    float r = p.x > 0.0
                  ? (p.y > 0.0 ? radii.z : radii.y)
                  : (p.y > 0.0 ? radii.w : radii.x);
    float2 q = abs(p) - halfSize + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

//! 0xAABBGGRR to a color
inline float4 UnpackColor(uint packedColor)
{
    return float4((uint4(packedColor) >> uint4(0, 8, 16, 24)) & 0xFF) / 255.0;
}

inline float2 sqr(float2 x) { return x * x; }

// ---------------------------------------------------------
// - Vertex Input

struct VSInput
{
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    uint drawItemIndex : TEXCOORD1;
};

