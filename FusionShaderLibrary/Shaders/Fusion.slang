import Fusion.Core;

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

[shader("fragment")]
float4 PSMain(VSOutput input) : SV_Target
{
    FUIDrawItem item = _DrawItems[input.drawItemIndex];
    float4 color = input.color;
    float2 uv = input.uv;
    const FUIDrawItemFlags flags = item.flags;

    // - Clipping -
    // Walk the clip chain from innermost to outermost, multiplying alpha at
    // each level. Unrolled to 8 iterations — the break turns into a GPU
    // conditional move, adding no branch overhead.

    int clipIdx = item.clipRectIndex;
    [unroll]
    for (int clipDepth = 0; clipDepth < MAX_CLIP_RECT_DEPTH; clipDepth++)
    {
        if (clipIdx < 0) break;
        FUIClipRect clip = _ClipRects[clipIdx];
        float2 clipLocalPos = mul(float4(input.layerPos, 0.0, 1.0), clip.clipInverseTransform).xy;
        float dist = SDFRoundedRect(clipLocalPos, clip.clipHalfSize, clip.cornerRadii);
        color.a *= saturate(0.5 - dist);
        clipIdx = clip.parentClipIndex;
    }

    // - Shading -

    if (item.shaderType == FUIShaderType::Texture)
    {
        float2 sampleUVMin = float2(item.data[0], item.data[1]);
        float2 sampleUVMax = float2(item.data[2], item.data[3]);
        float2 fitOffset = float2(item.data[4], item.data[5]);
        float2 fitSize = float2(item.data[6], item.data[7]);

        const bool contain = flags & FUIDrawItemFlags::ImageFitContain;
        const bool cover = flags & FUIDrawItemFlags::ImageFitCover;
        const bool tileX = flags & FUIDrawItemFlags::TextureTileX;
        const bool tileY = flags & FUIDrawItemFlags::TextureTileY;
        const bool noTile = !tileX && !tileY;

        float2 imgUV = (input.uv - fitOffset) / fitSize;
        float2 dx = ddx(imgUV);
        float2 dy = ddy(imgUV);
        if (tileX) imgUV.x = frac(imgUV.x);
        if (tileY) imgUV.y = frac(imgUV.y);

        float2 uvScale = sampleUVMax - sampleUVMin;

        float2 sampleUV = lerp(sampleUVMin, sampleUVMax, imgUV);
        float4 sampleColor;

        if ((!tileX && (imgUV.x < 0 || imgUV.x > 1)) || (!tileY && (imgUV.y < 0 || imgUV.y > 1)))
            sampleColor = float4(0, 0, 0, 0);
        else
            sampleColor = _TextureArray.SampleGrad(_Sampler, float3(sampleUV, item.textureIndex), dx * uvScale, dy * uvScale);

        color *= sampleColor;
    }
    else if (item.shaderType == FUIShaderType::LinearGradient)
    {
        float angle = item.data[0];
        float offset = item.data[3]; // only pens have one

        float2 dir = float2(cos(angle), sin(angle));
        float range = abs(dir.x) + abs(dir.y);

        // Half of a pen's thickness lies outside the shape, where the position is below 0 or above 1.
        float gradientT = saturate(dot(uv - 0.5, dir) / range + 0.5);
        if (offset != 0)
            gradientT = frac(gradientT + offset);

        color *= SampleGradient(item, gradientT);
    }
    else if (item.shaderType == FUIShaderType::RadialGradient)
    {
        const float2 center = float2(item.data[1], item.data[2]);
        const float radius = max(item.data[3], 0.00001);

        color *= SampleGradient(item, length(uv - center) / radius);
    }
    else if (item.shaderType == FUIShaderType::ConicGradient)
    {
        const float startAngle = item.data[0];
        const float2 center = float2(item.data[1], item.data[2]);
        const float2 rectSize = float2(item.data[4], item.data[5]);

        // In UV space the angles would be stretched on a shape that isn't square.
        const float2 dir = (uv - center) * rectSize;
        const float angle = any(dir != 0) ? atan2(dir.y, dir.x) : 0.0; // atan2(0, 0) is undefined

        // The end of the gradient meets its start here. They blend over one pixel, so that the edge isn't jagged.
        const float2 seam = float2(cos(startAngle), sin(startAngle));
        float seamDistance = dir.y * seam.x - dir.x * seam.y;
        seamDistance /= max(fwidth(seamDistance), 0.00001);

        if (abs(seamDistance) < 0.5 && dot(dir, seam) > 0)
            color *= lerp(SampleGradient(item, 1.0), SampleGradient(item, 0.0), seamDistance + 0.5);
        else
            color *= SampleGradient(item, frac((angle - startAngle) / TWO_PI));
    }
    else if (item.shaderType == FUIShaderType::SDFText)
    {
        float pxRange = item.data[0];
        float atlasSize = item.data[1];

        // How many atlas texels correspond to one unit of SDF distance
        float2 unitRange = float2(pxRange / atlasSize, pxRange / atlasSize);

        float2 fw = fwidth(uv);

        // How many screen pixels correspond to one atlas texel at current scale
        // float2 screenTexSize = float2(1.0) / fw;
        float2 screenTexSize = rsqrt(sqr(ddx(uv)) + sqr(ddy(uv)));

        // Effective screen-pixel range of the SDF transition band
        float screenPxRange = max(0.5 * dot(unitRange, screenTexSize), 1.0);

        float sd = _FontAtlas.Sample(_Sampler, float3(uv, float(item.textureIndex)));

        float screenPxDistance = screenPxRange * (sd - 0.5);
        float alpha = clamp(screenPxDistance + 0.5, 0.0, 1.0);

        color.a *= alpha;
    }

    return color;
}
