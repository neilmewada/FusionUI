import Fusion.Core;

// Draws everything in the UI. Each triangle belongs to a draw item, which says how to color it.

static const float TWO_PI = 6.28318530718;

struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    nointerpolation uint drawItemIndex : TEXCOORD1;
    float2 layerPos : TEXCOORD2;
};

[shader("vertex")]
VSOutput VSMain(VSInput input)
{
    VSOutput output;
    output.position = mul(mul(float4(input.position, 0.0, 1.0), _LayerTransform), _ViewProjectionMatrix);
    output.uv = input.uv;
    output.color = input.color;
    output.color.a *= _LayerOpacity;
    output.drawItemIndex = input.drawItemIndex;
    output.layerPos = input.position;
    return output;
}

// ---------------------------------------------------------
// - Clipping -

//! How much of the pixel is inside the item's clip and all its parents: 1 = inside, 0 = outside.
float ClipAlpha(FUIDrawItem item, float2 layerPos)
{
    float alpha = 1.0;
    int clipIndex = item.clipRectIndex;

    [unroll]
    for (int depth = 0; depth < MAX_CLIP_RECT_DEPTH; depth++)
    {
        if (clipIndex < 0)
            break;

        const FUIClipRect clip = _ClipRects[clipIndex];
        const float2 clipPos = mul(float4(layerPos, 0.0, 1.0), clip.clipInverseTransform).xy;
        const float distance = SDFRoundedRect(clipPos, clip.clipHalfSize, clip.cornerRadii);

        alpha *= saturate(0.5 - distance); // fades over one pixel at the edge
        clipIndex = clip.parentClipIndex;
    }

    return alpha;
}

// ---------------------------------------------------------
// - Images -

//! Images share one big atlas texture, so the sampler can't tile them or stop at their edges. This does both by hand.
float4 ImageColor(FUIDrawItem item, float2 uv)
{
    const bool tileX = item.drawItemFlags & EUIDrawItemFlags::TextureTileX;
    const bool tileY = item.drawItemFlags & EUIDrawItemFlags::TextureTileY;

    // 0 to 1 across one copy of the image
    float2 imageUV = (uv - item.imageFitOffset) / item.imageFitSize;

    // The step to the next pixel, which tells the sampler how much of the image this pixel covers.
    // Must come before frac(): its jump from 1 to 0 would blur the edges between tiles.
    const float2 dx = ddx(imageUV);
    const float2 dy = ddy(imageUV);

    if (tileX) imageUV.x = frac(imageUV.x);
    if (tileY) imageUV.y = frac(imageUV.y);

    // Past the edges of this image, the atlas holds other images.
    const bool outsideX = imageUV.x < 0 || imageUV.x > 1;
    const bool outsideY = imageUV.y < 0 || imageUV.y > 1;
    if (outsideX || outsideY)
        return float4(0, 0, 0, 0);

    const float2 atlasUV = lerp(item.imageUVMin, item.imageUVMax, imageUV);

    // dx and dy are steps across the image, but SampleGrad needs steps across the whole atlas.
    const float2 atlasScale = item.imageUVMax - item.imageUVMin;
    return _TextureArray.SampleGrad(_Sampler, float3(atlasUV, item.textureIndex), dx * atlasScale, dy * atlasScale);
}

// ---------------------------------------------------------
// - Gradients -

//! The gradient's color at a position. Before the first stop and after the last one, it is that stop's color.
float4 SampleGradient(FUIDrawItem item, float position)
{
    FUIGradientStop left = _GradientStops[item.gradientStartIndex];
    if (position <= left.position)
        return UnpackColor(left.packedColor);

    for (int i = 1; i < item.gradientStopCount; i++)
    {
        const FUIGradientStop right = _GradientStops[item.gradientStartIndex + i];

        if (position < right.position)
        {
            const float t = (position - left.position) / (right.position - left.position);
            return lerp(UnpackColor(left.packedColor), UnpackColor(right.packedColor), t);
        }

        left = right;
    }

    return UnpackColor(left.packedColor);
}

float4 LinearGradientColor(FUIDrawItem item, float2 uv)
{
    const float2 dir = float2(cos(item.gradientAngle), sin(item.gradientAngle));
    const float range = abs(dir.x) + abs(dir.y); // makes the gradient reach from corner to corner at any angle

    // Half of a pen's thickness lies outside the shape, where the position is below 0 or above 1.
    float position = saturate(dot(uv - 0.5, dir) / range + 0.5);

    if (item.gradientOffset != 0)
        position = frac(position + item.gradientOffset);

    return SampleGradient(item, position);
}

float4 RadialGradientColor(FUIDrawItem item, float2 uv)
{
    const float radius = max(item.gradientRadius, 0.00001);
    return SampleGradient(item, length(uv - item.gradientCenter) / radius);
}

float4 ConicGradientColor(FUIDrawItem item, float2 uv)
{
    // In UV space the angles would be stretched on a shape that isn't square.
    const float2 dir = (uv - item.gradientCenter) * item.gradientRectSize;
    const float angle = any(dir != 0) ? atan2(dir.y, dir.x) : 0.0; // atan2(0, 0) is undefined

    // The end of the gradient meets its start here. They blend over one pixel, so that the edge isn't jagged.
    const float2 seam = float2(cos(item.gradientAngle), sin(item.gradientAngle));
    float seamDistance = dir.y * seam.x - dir.x * seam.y;
    seamDistance /= max(fwidth(seamDistance), 0.00001);

    if (abs(seamDistance) < 0.5 && dot(dir, seam) > 0)
        return lerp(SampleGradient(item, 1.0), SampleGradient(item, 0.0), seamDistance + 0.5);

    return SampleGradient(item, frac((angle - item.gradientAngle) / TWO_PI));
}

// ---------------------------------------------------------
// - Text -

//! How much of the pixel the glyph covers. The font atlas stores the distance to the glyph's edge, which is at 0.5.
float TextAlpha(FUIDrawItem item, float2 uv)
{
    const float distance = _FontAtlas.Sample(_Sampler, float3(uv, item.textureIndex));

    // The atlas distance goes from 0 to 1 over this many screen pixels.
    const float2 uvRange = float2(item.fontPixelRange / item.fontAtlasSize);
    const float2 pixelsPerUV = rsqrt(sqr(ddx(uv)) + sqr(ddy(uv)));
    const float screenPixelRange = max(0.5 * dot(uvRange, pixelsPerUV), 1.0);

    return saturate(screenPixelRange * (distance - 0.5) + 0.5);
}

// ---------------------------------------------------------

[shader("fragment")]
float4 PSMain(VSOutput input) : SV_Target
{
    const FUIDrawItem item = _DrawItems[input.drawItemIndex];

    float4 color = input.color;
    color.a *= ClipAlpha(item, input.layerPos);

    switch (item.shaderType)
    {
    case EUIShaderType::Texture:        color *= ImageColor(item, input.uv); break;
    case EUIShaderType::LinearGradient: color *= LinearGradientColor(item, input.uv); break;
    case EUIShaderType::RadialGradient: color *= RadialGradientColor(item, input.uv); break;
    case EUIShaderType::ConicGradient:  color *= ConicGradientColor(item, input.uv); break;
    case EUIShaderType::SDFText:        color.a *= TextAlpha(item, input.uv); break;
    default: break; // SolidColor: just the vertex color
    }

    return color;
}
