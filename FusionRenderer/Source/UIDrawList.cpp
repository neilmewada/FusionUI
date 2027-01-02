#include "Fusion/Renderer.h"

// Credit: Dear Imgui
#define IM_NORMALIZE2F_OVER_ZERO(VX,VY)     { float d2 = VX*VX + VY*VY; if (d2 > 0.0f) { float inv_len = ImRsqrt(d2); VX *= inv_len; VY *= inv_len; } } (void)0
#define IM_FIXNORMAL2F_MAX_INVLEN2          100.0f // 500.0f (see #4053, #3366)
#define IM_FIXNORMAL2F(VX,VY)               { float d2 = VX*VX + VY*VY; if (d2 > 0.000001f) { float inv_len2 = 1.0f / d2; if (inv_len2 > IM_FIXNORMAL2F_MAX_INVLEN2) inv_len2 = IM_FIXNORMAL2F_MAX_INVLEN2; VX *= inv_len2; VY *= inv_len2; } } (void)0
static inline float ImRsqrt(float x) { return 1.0f / sqrtf(x); }

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

    void FUIDrawList::Clear()
    {
        ZoneScoped;

        vertexArray.Clear();
        indexArray.Clear();
        drawItemArray.Clear();
        clipRectArray.Clear();
        gradientStopArray.Clear();
        drawCmdArray.Clear();

        vertexWritePtr = nullptr;
        indexWritePtr = nullptr;
        vertexCurrentIdx = 0;

        // First draw item is always the default one
        drawItemArray.Insert(FUIDrawItem{
            .shaderType = EUIShaderType::SolidColor,
            .textureIndex = 0,
            .samplerIndex = 0,
            .drawItemFlags = EUIDrawItemFlags::None,
            .clipRectIndex = 0,//-1,
            .gradientStartIndex = 0,
            .gradientStopCount = 0,
            .userFlags = 0
        });
    }

    void FUIDrawList::Finalize()
    {
        // indexCount is maintained incrementally by prim functions (e.g. PrimRect).
        // Nothing to do here.
    }

    u32 FUIDrawList::AddDrawItem(const FUIDrawItem& item)
    {
        u32 index = (u32)drawItemArray.Size();
        drawItemArray.Insert(item);
        return index;
    }

    FUIDrawCmd& FUIDrawList::NewDrawCmd()
    {
        if (!drawCmdArray.IsEmpty() && drawCmdArray.Last().IndexCount == 0)
            return drawCmdArray.Last(); // already a clean boundary, reuse it

        FUIDrawCmd cmd{};
        cmd.IndexOffset = (u32)indexArray.Size();
        cmd.VertexOffset = 0;
        cmd.BlendMode = drawCmdArray.IsEmpty() ? EUIBlendMode::Normal : drawCmdArray.Last().BlendMode;
        drawCmdArray.Insert(cmd);

        return drawCmdArray.Last();
    }

    FUIDrawCmd& FUIDrawList::AcquireDrawCmd()
    {
        if (!drawCmdArray.IsEmpty())
        {
            auto& last = drawCmdArray.Last();
            if (last.BlendMode == blendMode)
            {
                return last;
            }

            if (last.IndexCount == 0)
            {
                // Last command had nothing written — reuse the slot with the new state
                last.BlendMode = blendMode;
                return last;
            }
        }

        FUIDrawCmd cmd{};
        cmd.IndexOffset = (u32)indexArray.Size();
        cmd.VertexOffset = 0;
        cmd.BlendMode = blendMode;
        drawCmdArray.Insert(cmd);

        return drawCmdArray.Last();
    }

    void FUIDrawList::PrimReserve(int vertexCount, int indexCount)
    {
        ZoneScoped;

        SizeT curVertexCount = vertexArray.Size();

        vertexArray.Insert(vertexCount, {});
        vertexWritePtr = vertexArray.Data() + curVertexCount;

        SizeT curIndexCount = indexArray.Size();

        indexArray.Insert(indexCount, {});
        indexWritePtr = indexArray.Data() + curIndexCount;
    }

    void FUIDrawList::AddPolyLine(const FVec2* points, int numPoints, u32 color, f32 thickness, bool closed, bool antiAliased, u32 drawItemIndex, const f32* uvXValues, const FRect* minMaxPos,
        const FUILineEnd& start, const FUILineEnd& end)
    {
        ZoneScoped;

        if (points == nullptr || numPoints <= 0)
            return;
        if ((color & ColorAlphaMask) == 0)
            return;

        // A flat end fades over one pixel, half of it inside the line. So the solid part has to stop earlier.
        bool fadesAtStart = antiAliased && !closed && !start.IsRound && !start.JoinsTo;
        bool fadesAtEnd = antiAliased && !closed && !end.IsRound && !end.JoinsTo;
        f32 fadeLength = fringeScale;

        if (fadesAtStart || fadesAtEnd)
        {
            f32 length = 0.0f;
            for (int i = 1; i < numPoints; i++)
                length += FVec2::Distance(points[i - 1], points[i]);

            if (length <= 0.0f)
            {
                fadesAtStart = fadesAtEnd = false;
            }
            else
            {
                f32 inside;
                if (fadesAtStart && fadesAtEnd)
                {
                    // Something has to be left, because the line gets its direction from it.
                    const f32 solidLength = FMath::Max(length - fringeScale, FMath::Min(length, 0.05f));
                    inside = (length - solidLength) * 0.5f;

                    // Too short for both fades, so it gets fainter instead of longer.
                    if (length < fringeScale)
                    {
                        const u32 alpha = (u32)((f32)(color >> 24) * length / fringeScale + 0.5f);
                        color = (color & ~ColorAlphaMask) | (alpha << 24);
                    }
                }
                else
                {
                    inside = FMath::Min(fringeScale, length) * 0.5f;
                    fadeLength = inside + fringeScale * 0.5f;
                }

                ShortenLine(points, numPoints, uvXValues, length, fadesAtStart ? inside : 0.0f, fadesAtEnd ? inside : 0.0f);
                points = shortenedPoints.Data();
                numPoints = (int)shortenedPoints.Size();
                uvXValues = uvXValues ? shortenedUVXValues.Data() : nullptr;
            }
        }

        auto getUV = [&](int i, FVec2 pos) -> FVec2 {
            if (uvXValues)
                return FVec2(uvXValues[i], 0.5f);
            if (!minMaxPos)
                return FVec2(0, 0);

            // A horizontal or vertical line has no size in one direction.
            const FVec2 size = minMaxPos->GetSize();
            const FVec2 offset = pos - minMaxPos->GetTopLeft();
            return FVec2(size.x > 0 ? offset.x / size.x : 0.0f, size.y > 0 ? offset.y / size.y : 0.0f);
        };

        const int count = closed ? numPoints : numPoints - 1; // The number of line segments we need to draw
        const bool thickLine = (thickness > fringeScale);

        const FUIIndex firstVertexIdx = vertexCurrentIdx;

        FUIDrawCmd& drawCmd = AcquireDrawCmd();

        if (antiAliased)
        {
            // [PATH 1]
            // Anti-aliased stroke
            const float AA_SIZE = fringeScale;
            const u32 transparentColor = color & ~ColorAlphaMask;

            // Thicknesses <1.0 should behave like thickness 1.0
            thickness = FMath::Max(thickness, 1.0f);

            const int indexCount = (thickLine ? count * 18 : count * 12);
            const int vertexCount = (thickLine ? numPoints * 4 : numPoints * 3);
            PrimReserve(vertexCount, indexCount);

            // Temporary buffer
            // The first <numPoints> items are normals at each line point, then after that there are either 2 or 4 temp points for each line point
            temporaryPoints.Clear();
            temporaryPoints.Insert(numPoints * (thickLine ? 5 : 3));
            FVec2* tempNormals = temporaryPoints.Data();
            FVec2* tempPoints = tempNormals + numPoints;

            // Calculate normals (tangents) for each line segment
            for (int i1 = 0; i1 < count; i1++)
            {
                const int i2 = (i1 + 1) == numPoints ? 0 : i1 + 1;
                float dx = points[i2].x - points[i1].x;
                float dy = points[i2].y - points[i1].y;
                IM_NORMALIZE2F_OVER_ZERO(dx, dy);
                tempNormals[i1].x = dy;
                tempNormals[i1].y = -dx;
            }

            // A point that is there twice has no direction. Without one, the line would change its thickness there.
            for (int i = 1; i < count; i++)
                if (tempNormals[i] == FVec2())
                    tempNormals[i] = tempNormals[i - 1];
            for (int i = count - 2; i >= 0; i--)
                if (tempNormals[i] == FVec2())
                    tempNormals[i] = tempNormals[i + 1];

            FVec2 startNormal = tempNormals[0];

            if (!closed)
            {
                tempNormals[numPoints - 1] = tempNormals[numPoints - 2];

                if (end.JoinsTo && *end.JoinsTo != points[numPoints - 1])
                {
                    float dx = end.JoinsTo->x - points[numPoints - 1].x;
                    float dy = end.JoinsTo->y - points[numPoints - 1].y;
                    IM_NORMALIZE2F_OVER_ZERO(dx, dy);
                    tempNormals[numPoints - 1] = FVec2(dy, -dx); // The loops below blend it into the last point.
                }

                if (start.JoinsTo && *start.JoinsTo != points[0])
                {
                    float dx = points[0].x - start.JoinsTo->x;
                    float dy = points[0].y - start.JoinsTo->y;
                    IM_NORMALIZE2F_OVER_ZERO(dx, dy);
                    startNormal = (startNormal + FVec2(dy, -dx)) * 0.5f;
                    IM_FIXNORMAL2F(startNormal.x, startNormal.y);
                }
            }

            if (!thickLine)
            {
                const float half_draw_size = AA_SIZE;

                // If line is not closed, the loop below doesn't get to the first point
                if (!closed)
                {
                    tempPoints[0] = points[0] + startNormal * half_draw_size;
                    tempPoints[1] = points[0] - startNormal * half_draw_size;
                }

                // Generate the indices to form a number of triangles for each line segment, and the vertices for the line edges
                // This takes points n and n+1 and writes into n+1, with the first point in a closed line being generated from the final one (as n+1 wraps)
                // FIXME-OPT: Merge the different loops, possibly remove the temporary buffer.
                unsigned int idx1 = vertexCurrentIdx; // Vertex index for start of line segment
                for (int i1 = 0; i1 < count; i1++) // i1 is the first point of the line segment
                {
                    const int i2 = (i1 + 1) == numPoints ? 0 : i1 + 1; // i2 is the second point of the line segment
                    const unsigned int idx2 = ((i1 + 1) == numPoints) ? vertexCurrentIdx : (idx1 + 3); // Vertex index for end of segment

                    // Average normals
                    float dm_x = (tempNormals[i1].x + tempNormals[i2].x) * 0.5f;
                    float dm_y = (tempNormals[i1].y + tempNormals[i2].y) * 0.5f;
                    IM_FIXNORMAL2F(dm_x, dm_y);
                    dm_x *= half_draw_size; // dm_x, dm_y are offset to the outer edge of the AA area
                    dm_y *= half_draw_size;

                    // Add temporary vertexes for the outer edges
                    FVec2* out_vtx = &tempPoints[i2 * 2];
                    out_vtx[0].x = points[i2].x + dm_x;
                    out_vtx[0].y = points[i2].y + dm_y;
                    out_vtx[1].x = points[i2].x - dm_x;
                    out_vtx[1].y = points[i2].y - dm_y;

                    {
                        // Add indexes for four triangles
                        indexWritePtr[0] = (FUIIndex)(idx2 + 0); indexWritePtr[1] = (FUIIndex)(idx1 + 0); indexWritePtr[2] = (FUIIndex)(idx1 + 2);  // Right tri 1
                        indexWritePtr[3] = (FUIIndex)(idx1 + 2); indexWritePtr[4] = (FUIIndex)(idx2 + 2); indexWritePtr[5] = (FUIIndex)(idx2 + 0);  // Right tri 2
                        indexWritePtr[6] = (FUIIndex)(idx2 + 1); indexWritePtr[7] = (FUIIndex)(idx1 + 1); indexWritePtr[8] = (FUIIndex)(idx1 + 0);  // Left tri 1
                        indexWritePtr[9] = (FUIIndex)(idx1 + 0); indexWritePtr[10] = (FUIIndex)(idx2 + 0); indexWritePtr[11] = (FUIIndex)(idx2 + 1);// Left tri 2
                        indexWritePtr += 12;
                    }

                    idx1 = idx2;
                }

                {
                    // If we're not using a texture, we need the center vertex as well
                    for (int i = 0; i < numPoints; i++)
                    {
                        const FVec2 uv = getUV(i, points[i]);
                        vertexWritePtr[0].pos = points[i];             vertexWritePtr[0].uv = uv; vertexWritePtr[0].color = color;            vertexWritePtr[0].drawItemIndex = drawItemIndex; // Center of line
                        vertexWritePtr[1].pos = tempPoints[i * 2 + 0]; vertexWritePtr[1].uv = uv; vertexWritePtr[1].color = transparentColor; vertexWritePtr[1].drawItemIndex = drawItemIndex; // Left-side outer edge
                        vertexWritePtr[2].pos = tempPoints[i * 2 + 1]; vertexWritePtr[2].uv = uv; vertexWritePtr[2].color = transparentColor; vertexWritePtr[2].drawItemIndex = drawItemIndex; // Right-side outer edge
                        vertexWritePtr += 3;
                    }
                }
            }
            else
            {
                // [PATH 2] Non texture-based lines (thick): we need to draw the solid line core and thus require four vertices per point
                const float half_inner_thickness = (thickness - AA_SIZE) * 0.5f;

                // If line is not closed, the loop below doesn't get to the first point
                if (!closed)
                {
                    tempPoints[0] = points[0] + startNormal * (half_inner_thickness + AA_SIZE);
                    tempPoints[1] = points[0] + startNormal * (half_inner_thickness);
                    tempPoints[2] = points[0] - startNormal * (half_inner_thickness);
                    tempPoints[3] = points[0] - startNormal * (half_inner_thickness + AA_SIZE);
                }

                // Generate the indices to form a number of triangles for each line segment, and the vertices for the line edges
                // This takes points n and n+1 and writes into n+1, with the first point in a closed line being generated from the final one (as n+1 wraps)
                // FIXME-OPT: Merge the different loops, possibly remove the temporary buffer.
                unsigned int idx1 = vertexCurrentIdx; // Vertex index for start of line segment
                for (int i1 = 0; i1 < count; i1++) // i1 is the first point of the line segment
                {
                    const int i2 = (i1 + 1) == numPoints ? 0 : (i1 + 1); // i2 is the second point of the line segment
                    const unsigned int idx2 = (i1 + 1) == numPoints ? vertexCurrentIdx : (idx1 + 4); // Vertex index for end of segment

                    // Average normals
                    float dm_x = (tempNormals[i1].x + tempNormals[i2].x) * 0.5f;
                    float dm_y = (tempNormals[i1].y + tempNormals[i2].y) * 0.5f;
                    IM_FIXNORMAL2F(dm_x, dm_y);
                    float dm_out_x = dm_x * (half_inner_thickness + AA_SIZE);
                    float dm_out_y = dm_y * (half_inner_thickness + AA_SIZE);
                    float dm_in_x = dm_x * half_inner_thickness;
                    float dm_in_y = dm_y * half_inner_thickness;

                    // Add temporary vertices
                    FVec2* out_vtx = &tempPoints[i2 * 4];
                    out_vtx[0].x = points[i2].x + dm_out_x;
                    out_vtx[0].y = points[i2].y + dm_out_y;
                    out_vtx[1].x = points[i2].x + dm_in_x;
                    out_vtx[1].y = points[i2].y + dm_in_y;
                    out_vtx[2].x = points[i2].x - dm_in_x;
                    out_vtx[2].y = points[i2].y - dm_in_y;
                    out_vtx[3].x = points[i2].x - dm_out_x;
                    out_vtx[3].y = points[i2].y - dm_out_y;

                    // Add indexes
                    indexWritePtr[0] = (FUIIndex)(idx2 + 1); indexWritePtr[1] = (FUIIndex)(idx1 + 1); indexWritePtr[2] = (FUIIndex)(idx1 + 2);
                    indexWritePtr[3] = (FUIIndex)(idx1 + 2); indexWritePtr[4] = (FUIIndex)(idx2 + 2); indexWritePtr[5] = (FUIIndex)(idx2 + 1);
                    indexWritePtr[6] = (FUIIndex)(idx2 + 1); indexWritePtr[7] = (FUIIndex)(idx1 + 1); indexWritePtr[8] = (FUIIndex)(idx1 + 0);
                    indexWritePtr[9] = (FUIIndex)(idx1 + 0); indexWritePtr[10] = (FUIIndex)(idx2 + 0); indexWritePtr[11] = (FUIIndex)(idx2 + 1);
                    indexWritePtr[12] = (FUIIndex)(idx2 + 2); indexWritePtr[13] = (FUIIndex)(idx1 + 2); indexWritePtr[14] = (FUIIndex)(idx1 + 3);
                    indexWritePtr[15] = (FUIIndex)(idx1 + 3); indexWritePtr[16] = (FUIIndex)(idx2 + 3); indexWritePtr[17] = (FUIIndex)(idx2 + 2);
                    indexWritePtr += 18;

                    idx1 = idx2;
                }

                // Add vertices
                for (int i = 0; i < numPoints; i++)
                {
                    const FVec2 uv = getUV(i, tempPoints[i * 4 + 1]);
                    const FVec2 uvB = getUV(i, tempPoints[i * 4 + 2]);
                    vertexWritePtr[0].pos = tempPoints[i * 4 + 0]; vertexWritePtr[0].uv = uv; vertexWritePtr[0].color = transparentColor; vertexWritePtr[0].drawItemIndex = drawItemIndex;
                    vertexWritePtr[1].pos = tempPoints[i * 4 + 1]; vertexWritePtr[1].uv = uv; vertexWritePtr[1].color = color;            vertexWritePtr[1].drawItemIndex = drawItemIndex;
                    vertexWritePtr[2].pos = tempPoints[i * 4 + 2]; vertexWritePtr[2].uv = uvB; vertexWritePtr[2].color = color;            vertexWritePtr[2].drawItemIndex = drawItemIndex;
                    vertexWritePtr[3].pos = tempPoints[i * 4 + 3]; vertexWritePtr[3].uv = uvB; vertexWritePtr[3].color = transparentColor; vertexWritePtr[3].drawItemIndex = drawItemIndex;
                    vertexWritePtr += 4;
                }
            }

            vertexCurrentIdx += vertexCount;
            drawCmd.IndexCount += indexCount;
        }
        else
        {
            // [PATH 4] Non texture-based, Non anti-aliased lines
            const int indexCount = count * 6;
            const int vertexCount = count * 4;    // FIXME-OPT: Not sharing edges
            PrimReserve(vertexCount, indexCount);

            for (int i1 = 0; i1 < count; i1++)
            {
                const int i2 = (i1 + 1) == numPoints ? 0 : i1 + 1;
                const FVec2& p1 = points[i1];
                const FVec2& p2 = points[i2];

                float dx = p2.x - p1.x;
                float dy = p2.y - p1.y;
                IM_NORMALIZE2F_OVER_ZERO(dx, dy);
                dx *= (thickness * 0.5f);
                dy *= (thickness * 0.5f);

                const FVec2 uv1 = getUV(i1, p1);
                const FVec2 uv2 = getUV(i2, p2);
                vertexWritePtr[0].pos.x = p1.x + dy; vertexWritePtr[0].pos.y = p1.y - dx; vertexWritePtr[0].uv = uv1; vertexWritePtr[0].color = color; vertexWritePtr[0].drawItemIndex = drawItemIndex;
                vertexWritePtr[1].pos.x = p2.x + dy; vertexWritePtr[1].pos.y = p2.y - dx; vertexWritePtr[1].uv = uv2; vertexWritePtr[1].color = color; vertexWritePtr[1].drawItemIndex = drawItemIndex;
                vertexWritePtr[2].pos.x = p2.x - dy; vertexWritePtr[2].pos.y = p2.y + dx; vertexWritePtr[2].uv = uv2; vertexWritePtr[2].color = color; vertexWritePtr[2].drawItemIndex = drawItemIndex;
                vertexWritePtr[3].pos.x = p1.x - dy; vertexWritePtr[3].pos.y = p1.y + dx; vertexWritePtr[3].uv = uv1; vertexWritePtr[3].color = color; vertexWritePtr[3].drawItemIndex = drawItemIndex;
                vertexWritePtr += 4;

                indexWritePtr[0] = (FUIIndex)(vertexCurrentIdx); indexWritePtr[1] = (FUIIndex)(vertexCurrentIdx + 1); indexWritePtr[2] = (FUIIndex)(vertexCurrentIdx + 2);
                indexWritePtr[3] = (FUIIndex)(vertexCurrentIdx); indexWritePtr[4] = (FUIIndex)(vertexCurrentIdx + 2); indexWritePtr[5] = (FUIIndex)(vertexCurrentIdx + 3);
                indexWritePtr += 6;
                vertexCurrentIdx += 4;
            }

            drawCmd.IndexCount += indexCount;
        }

        // - Caps -

        const bool hasStartCap = !closed && start.IsRound && !start.JoinsTo;
        const bool hasEndCap = !closed && end.IsRound && !end.JoinsTo;
        if (!hasStartCap && !hasEndCap && !fadesAtStart && !fadesAtEnd)
            return;

        // The ends may repeat a point, so look for the first and last parts that have a length.
        int firstSegment = 0, lastSegment = count - 1;
        while (firstSegment < count && points[firstSegment] == points[firstSegment + 1])
            firstSegment++;
        while (lastSegment >= 0 && points[lastSegment] == points[lastSegment + 1])
            lastSegment--;
        if (firstSegment > lastSegment)
            return;

        // Pointing outwards.
        const FVec2 startDirection = (points[firstSegment] - points[firstSegment + 1]).GetNormalized();
        const FVec2 endDirection = (points[lastSegment + 1] - points[lastSegment]).GetNormalized();

        FCapCorners startCorners, endCorners;
        f32 innerRadius, outerRadius;

        if (!antiAliased)
        {
            const FUIIndex first = firstVertexIdx + (FUIIndex)firstSegment * 4, last = firstVertexIdx + (FUIIndex)lastSegment * 4;
            startCorners = { first + 0, first + 0, first + 3, first + 3 };
            endCorners = { last + 1, last + 1, last + 2, last + 2 };
            innerRadius = outerRadius = thickness * 0.5f;
        }
        else if (thickLine)
        {
            const FUIIndex first = firstVertexIdx, last = firstVertexIdx + (FUIIndex)(numPoints - 1) * 4;
            startCorners = { first + 1, first + 0, first + 2, first + 3 };
            endCorners = { last + 1, last + 0, last + 2, last + 3 };
            innerRadius = (thickness - fringeScale) * 0.5f;
            outerRadius = innerRadius + fringeScale;
        }
        else
        {
            const FUIIndex first = firstVertexIdx, last = firstVertexIdx + (FUIIndex)(numPoints - 1) * 3;
            startCorners = { first, first + 1, first, first + 2 };
            endCorners = { last, last + 1, last, last + 2 };
            innerRadius = 0.0f;
            outerRadius = fringeScale;
        }

        const bool endsMeet = numPoints > 2 && FVec2::Distance(points[0], points[numPoints - 1]) < 0.01f;

        // Side A is the same side of the line at both ends.
        if (hasStartCap)
        {
            AddRoundCap(points[0], FVec2(-startDirection.y, startDirection.x), startDirection, endDirection, start.OtherEnd, endsMeet, innerRadius, outerRadius, startCorners, color, drawItemIndex,
                [&] (FVec2 point) { return getUV(0, point); });
        }
        if (hasEndCap)
        {
            AddRoundCap(points[numPoints - 1], FVec2(endDirection.y, -endDirection.x), endDirection, startDirection, end.OtherEnd, endsMeet, innerRadius, outerRadius, endCorners, color, drawItemIndex,
                [&] (FVec2 point) { return getUV(numPoints - 1, point); });
        }

        if (fadesAtStart)
        {
            AddFlatEnd(points[0], FVec2(-startDirection.y, startDirection.x), startDirection, fadeLength, innerRadius, outerRadius, startCorners, color, drawItemIndex,
                [&] (FVec2 point) { return getUV(0, point); });
        }
        if (fadesAtEnd)
        {
            AddFlatEnd(points[numPoints - 1], FVec2(endDirection.y, -endDirection.x), endDirection, fadeLength, innerRadius, outerRadius, endCorners, color, drawItemIndex,
                [&] (FVec2 point) { return getUV(numPoints - 1, point); });
        }
    }

    void FUIDrawList::ShortenLine(const FVec2* points, int numPoints, const f32* uvXValues, f32 length, f32 atStart, f32 atEnd)
    {
        shortenedPoints.Clear();
        shortenedUVXValues.Clear();

        auto add = [&] (const FVec2& point, f32 uvX)
        {
            shortenedPoints.Insert(point);
            shortenedUVXValues.Insert(uvX);
        };
        auto addPoint = [&] (int i) { add(points[i], uvXValues ? uvXValues[i] : 0.0f); };

        const f32 from = atStart, to = length - atEnd;

        // Points right next to a new end are left out. Rounding errors would turn the line in a wrong direction there.
        constexpr f32 minDistance = 0.01f;

        if (atStart <= 0.0f)
            addPoint(0);

        f32 passed = 0.0f;
        for (int i = 1; i < numPoints; i++)
        {
            const f32 segmentLength = FVec2::Distance(points[i - 1], points[i]);
            const f32 segmentEnd = passed + segmentLength;

            auto addIfInside = [&] (f32 position)
            {
                if (position <= passed || position > segmentEnd)
                    return;

                const f32 t = (position - passed) / segmentLength;
                add(points[i - 1] + (points[i] - points[i - 1]) * t, uvXValues ? uvXValues[i - 1] + (uvXValues[i] - uvXValues[i - 1]) * t : 0.0f);
            };

            if (atStart > 0.0f)
                addIfInside(from);
            if (segmentLength > 0.0f && segmentEnd > from + minDistance && segmentEnd < to - minDistance)
                addPoint(i);
            if (atEnd > 0.0f)
                addIfInside(to);

            passed = segmentEnd;
        }

        if (atEnd <= 0.0f)
            addPoint(numPoints - 1);
    }

    void FUIDrawList::AddFlatEnd(const FVec2& center, const FVec2& sideNormal, const FVec2& direction, f32 fadeLength, f32 innerRadius, f32 outerRadius,
        const FCapCorners& corners, u32 color, u32 drawItemIndex, const FDelegate<FVec2(FVec2 point)>& pointToUV)
    {
        ZoneScoped;

        FUIDrawCmd& drawCmd = AcquireDrawCmd();

        constexpr int indexCount = 18;
        PrimReserve(4, indexCount);

        auto add = [&] (f32 side) -> FUIIndex
        {
            const FVec2 position = center + sideNormal * side + direction * fadeLength;

            vertexWritePtr->pos = position;
            vertexWritePtr->uv = pointToUV(position);
            vertexWritePtr->color = color & ~ColorAlphaMask;
            vertexWritePtr->drawItemIndex = drawItemIndex;
            vertexWritePtr++;
            return vertexCurrentIdx++;
        };

        const FUIIndex outerA = add(outerRadius), innerA = add(innerRadius), innerB = add(-innerRadius), outerB = add(-outerRadius);

        const FUIIndex indices[indexCount] = {
            corners.InnerA, innerA, innerB,         innerB, corners.InnerB, corners.InnerA,
            corners.InnerA, corners.OuterA, outerA, outerA, innerA, corners.InnerA,
            corners.InnerB, innerB, outerB,         outerB, corners.OuterB, corners.InnerB
        };
        for (FUIIndex index : indices)
            *indexWritePtr++ = index;

        drawCmd.IndexCount += indexCount;
    }

    void FUIDrawList::AddRoundCap(const FVec2& center, const FVec2& sideNormal, const FVec2& direction, const FVec2& otherDirection, const FVec2* otherEnd, bool endsMeet, f32 innerRadius, f32 outerRadius,
        const FCapCorners& corners, u32 color, u32 drawItemIndex, const FDelegate<FVec2(FVec2 point)>& pointToUV)
    {
        ZoneScoped;

        // The cap stops at the line halfway to the other end: this far from the center, in this direction.
        FVec2 limitDirection;
        f32 limit = 0.0f;
        if (otherEnd)
        {
            const f32 distance = FVec2::Distance(center, *otherEnd);
            if (distance >= 0.01f)
            {
                limitDirection = (*otherEnd - center) / distance;
                limit = distance * 0.5f;
            }
            else
            {
                // Both ends are at the same point, so only their directions tell which half belongs to which.
                limitDirection = endsMeet ? (direction - otherDirection).GetNormalized() : direction;
            }
        }

        constexpr f32 maxError = 0.1f;
        constexpr int maxSegments = 64;
        const int segments = FMath::Clamp((int)std::ceil(FMath::PI / std::acos(1.0f - FMath::Min(maxError / outerRadius, 1.0f))), 4, maxSegments);

        const bool hasInside = innerRadius > 0.0f;
        const bool hasSoftEdge = outerRadius > innerRadius;

        auto dot = [] (const FVec2& a, const FVec2& b) { return a.x * b.x + a.y * b.y; };

        FUIIndex inner[maxSegments + 1], outer[maxSegments + 1];

        FUIDrawCmd& drawCmd = AcquireDrawCmd();

        const int indexCount = (hasInside ? (segments - 1) * 3 : 0) + (hasSoftEdge ? segments * (hasInside ? 6 : 3) : 0);
        PrimReserve((segments + 1) * 2, indexCount);

        for (int i = 0; i <= segments; i++)
        {
            const f32 angle = FMath::PI * (f32)i / (f32)segments;
            const FVec2 ray = i == segments ? sideNormal * -1.0f : sideNormal * std::cos(angle) + direction * std::sin(angle);

            auto add = [&] (f32 radius, u32 vertexColor, FUIIndex sharedIndex) -> FUIIndex
            {
                FVec2 offset = ray * radius;
                const f32 beyondLimit = dot(offset, limitDirection) - limit;
                const bool isCut = beyondLimit > 0.0001f;
                if (isCut)
                {
                    offset = offset - limitDirection * beyondLimit;

                    // Never back into the line itself: stop where the limit crosses the end of the line.
                    const f32 sideTowardsLimit = dot(sideNormal, limitDirection);
                    if (i == 0 || i == segments || dot(offset, direction) < 0.0f)
                        offset = sideNormal * (limit / sideTowardsLimit);
                }
                const FVec2 position = center + offset;

                vertexWritePtr->pos = position;
                vertexWritePtr->uv = pointToUV(position);
                vertexWritePtr->color = vertexColor;
                vertexWritePtr->drawItemIndex = drawItemIndex;
                vertexWritePtr++;

                const FUIIndex index = vertexCurrentIdx++;
                return (i == 0 || i == segments) && !isCut ? sharedIndex : index;
            };

            inner[i] = add(innerRadius, color, i == 0 ? corners.InnerA : corners.InnerB);
            outer[i] = add(outerRadius, color & ~ColorAlphaMask, i == 0 ? corners.OuterA : corners.OuterB);
            if (!hasInside)
                inner[i] = corners.InnerA;
        }

        auto addTriangle = [&] (FUIIndex a, FUIIndex b, FUIIndex c)
        {
            indexWritePtr[0] = a; indexWritePtr[1] = b; indexWritePtr[2] = c;
            indexWritePtr += 3;
        };

        for (int i = 1; hasInside && i < segments; i++)
            addTriangle(inner[0], inner[i], inner[i + 1]);

        for (int i = 0; hasSoftEdge && i < segments; i++)
        {
            addTriangle(inner[i], outer[i], outer[i + 1]);
            if (hasInside)
                addTriangle(outer[i + 1], inner[i + 1], inner[i]);
        }

        drawCmd.IndexCount += indexCount;
    }

    void FUIDrawList::AddConvexPolyFilled(const FVec2* points, int numPoints, u32 color, bool antiAliased, u32 drawItemIndex, const FDelegate<FVec2(FVec2 point)>& pointToUV)
    {
        ZoneScoped;

        if (points == nullptr || numPoints < 3)
            return;
        if ((color & ColorAlphaMask) == 0)
            return;

        FUIDrawCmd& drawCmd = AcquireDrawCmd();

        //const FVec2 rectMin = minMaxPos ? minMaxPos->min : FVec2(0, 0);
        //const FVec2 rectSize = minMaxPos ? minMaxPos->GetSize() : FVec2(1, 1);

        if (antiAliased)
        {
            const float AA_SIZE = fringeScale;
            const u32 transparentColor = color & ~ColorAlphaMask;

            const int indexCount = (numPoints - 2) * 3 + numPoints * 6;
            const int vertexCount = numPoints * 2;
            PrimReserve(vertexCount, indexCount);

            // Compute per-edge outward normals
            temporaryPoints.Clear();
            temporaryPoints.Insert(numPoints, FVec2());
            FVec2* tempNormals = temporaryPoints.Data();

            for (int i0 = numPoints - 1, i1 = 0; i1 < numPoints; i0 = i1++)
            {
                float dx = points[i1].x - points[i0].x;
                float dy = points[i1].y - points[i0].y;
                IM_NORMALIZE2F_OVER_ZERO(dx, dy);
                tempNormals[i0].x = dy;
                tempNormals[i0].y = -dx;
            }

            // Layout: inner[i] = vertexCurrentIdx + i*2
            //         outer[i] = vertexCurrentIdx + i*2 + 1
            const FUIIndex vtxInnerIdx = vertexCurrentIdx;
            const FUIIndex vtxOuterIdx = vertexCurrentIdx + 1;

            // Fill indices: fan from inner vertex 0
            for (int i = 2; i < numPoints; i++)
            {
                indexWritePtr[0] = (FUIIndex)(vtxInnerIdx);
                indexWritePtr[1] = (FUIIndex)(vtxInnerIdx + (i - 1) * 2);
                indexWritePtr[2] = (FUIIndex)(vtxInnerIdx + i * 2);
                indexWritePtr += 3;
            }

            // Fringe indices
            for (int i0 = numPoints - 1, i1 = 0; i1 < numPoints; i0 = i1++)
            {
                indexWritePtr[0] = (FUIIndex)(vtxInnerIdx + i1 * 2);
                indexWritePtr[1] = (FUIIndex)(vtxInnerIdx + i0 * 2);
                indexWritePtr[2] = (FUIIndex)(vtxOuterIdx + i0 * 2);
                indexWritePtr[3] = (FUIIndex)(vtxOuterIdx + i0 * 2);
                indexWritePtr[4] = (FUIIndex)(vtxOuterIdx + i1 * 2);
                indexWritePtr[5] = (FUIIndex)(vtxInnerIdx + i1 * 2);
                indexWritePtr += 6;
            }

            // Vertices: average adjacent edge normals at each point
            for (int i0 = numPoints - 1, i1 = 0; i1 < numPoints; i0 = i1++)
            {
                float dm_x = (tempNormals[i0].x + tempNormals[i1].x) * 0.5f;
                float dm_y = (tempNormals[i0].y + tempNormals[i1].y) * 0.5f;
                IM_FIXNORMAL2F(dm_x, dm_y);
                dm_x *= AA_SIZE * 0.5f;
                dm_y *= AA_SIZE * 0.5f;

                const FVec2 uv = pointToUV.IsBound() ? pointToUV(points[i1]) : FVec2(0, 0);

                vertexWritePtr[0].pos = FVec2(points[i1].x - dm_x, points[i1].y - dm_y);
                vertexWritePtr[0].uv = uv; vertexWritePtr[0].color = color;
                vertexWritePtr[0].drawItemIndex = drawItemIndex;

                vertexWritePtr[1].pos = FVec2(points[i1].x + dm_x, points[i1].y + dm_y);
                vertexWritePtr[1].uv = uv; vertexWritePtr[1].color = transparentColor;
                vertexWritePtr[1].drawItemIndex = drawItemIndex;

                vertexWritePtr += 2;
            }

            vertexCurrentIdx += vertexCount;
            drawCmd.IndexCount += indexCount;
        }
        else
        {
            const int indexCount = (numPoints - 2) * 3;
            const int vertexCount = numPoints;
            PrimReserve(vertexCount, indexCount);

            for (int i = 0; i < numPoints; i++)
            {
                const FVec2 uv = pointToUV.IsBound() ? pointToUV(points[i]) : FVec2(0, 0);
                vertexWritePtr[i].pos = points[i];
                vertexWritePtr[i].uv = uv;
                vertexWritePtr[i].color = color;
                vertexWritePtr[i].drawItemIndex = drawItemIndex;
            }
            vertexWritePtr += numPoints;

            for (int i = 2; i < numPoints; i++)
            {
                indexWritePtr[0] = (FUIIndex)(vertexCurrentIdx);
                indexWritePtr[1] = (FUIIndex)(vertexCurrentIdx + i - 1);
                indexWritePtr[2] = (FUIIndex)(vertexCurrentIdx + i);
                indexWritePtr += 3;
            }

            vertexCurrentIdx += vertexCount;
            drawCmd.IndexCount += indexCount;
        }
    }

    void FUIDrawList::AddStripFilled(const FVec2* pointsA, const FVec2* pointsB, int numPoints, u32 color, bool antiAliased, u32 drawItemIndex, const FDelegate<FVec2(FVec2 point)>& pointToUV)
    {
        ZoneScoped;

        if (pointsA == nullptr || pointsB == nullptr || numPoints < 2)
            return;
        if ((color & ColorAlphaMask) == 0)
            return;

        auto cross = [] (FVec2 a, FVec2 b) { return a.x * b.y - a.y * b.x; };

        // Its sign tells which side of line A the strip is on.
        f32 area = 0.0f;
        for (int i = 1; i < numPoints; i++)
        {
            const FVec2 diagonal = pointsB[i] - pointsA[i - 1];
            area += cross(pointsA[i] - pointsA[i - 1], diagonal) + cross(diagonal, pointsB[i - 1] - pointsA[i - 1]);
        }
        if (area == 0.0f)
            return;

        // - Columns -

        stripColumns.Clear();
        stripColumns.Insert({ pointsA[0], pointsB[0], antiAliased ? 0.0f : 1.0f });

        for (int i = 1; i < numPoints; i++)
        {
            const FVec2 a0 = pointsA[i - 1], a1 = pointsA[i], b0 = pointsB[i - 1], b1 = pointsB[i];

            if (!antiAliased)
            {
                stripColumns.Insert({ a1, b1, 1.0f });
                continue;
            }

            // Measured straight across, since a steep strip is much thinner than it is tall.
            const FVec2 directionA = a1 == a0 ? FVec2() : (a1 - a0).GetNormalized();
            const FVec2 directionB = b1 == b0 ? FVec2() : (b1 - b0).GetNormalized();
            auto getThickness = [&] (FVec2 gap)
            {
                const f32 across = FMath::Max(FMath::Abs(cross(directionA, gap)), FMath::Abs(cross(directionB, gap)));
                const f32 height = FMath::Sqrt(FVec2::Dot(gap, gap));
                return (across > height * 0.0001f ? across : height) / fringeScale; // nothing is across a jump straight up or down
            };

            const f32 thickness0 = getThickness(b0 - a0), thickness1 = getThickness(b1 - a1);

            FStripColumn& previous = stripColumns.Last();
            previous.Coverage = FMath::Max(previous.Coverage, FMath::Min(thickness0, 1.0f));

            // Without a column where the strip gets a pixel thick, it would fade all the way to the next point.
            if ((thickness0 < 1.0f && thickness1 > 1.0f) || (thickness0 > 1.0f && thickness1 < 1.0f))
            {
                const f32 t = (1.0f - thickness0) / (thickness1 - thickness0);
                stripColumns.Insert({ FVec2::Lerp(a0, a1, t), FVec2::Lerp(b0, b1, t), 1.0f });
            }

            stripColumns.Insert({ a1, b1, FMath::Min(thickness1, 1.0f) });
        }

        const int numColumns = (int)stripColumns.Size();
        const int numOutline = numColumns * 2;

        // The outline goes along line A, then back along line B.
        auto getOutlineB = [&] (int column) { return numOutline - 1 - column; };
        auto getOutlinePoint = [&] (int i) { return i < numColumns ? stripColumns[i].A : stripColumns[getOutlineB(i)].B; };
        auto getUV = [&] (FVec2 point) { return pointToUV.IsBound() ? pointToUV(point) : FVec2(0, 0); };

        // Each outline point has an inner vertex, and with anti-aliasing a transparent outer one after it.
        const int perPoint = antiAliased ? 2 : 1;
        const int vertexCount = numOutline * perPoint;
        const int indexCount = (numColumns - 1) * 6 + (antiAliased ? numOutline * 6 : 0);

        FUIDrawCmd& drawCmd = AcquireDrawCmd();
        PrimReserve(vertexCount, indexCount);

        auto addQuad = [&] (int a, int b, int c, int d)
        {
            for (int corner : { a, b, c, a, c, d })
                *indexWritePtr++ = vertexCurrentIdx + (FUIIndex)corner;
        };
        auto addVertex = [&] (FVec2 pos, FVec2 uv, u32 vertexColor)
        {
            vertexWritePtr->pos = pos;
            vertexWritePtr->uv = uv;
            vertexWritePtr->color = vertexColor;
            vertexWritePtr->drawItemIndex = drawItemIndex;
            vertexWritePtr++;
        };

        for (int i = 1; i < numColumns; i++)
            addQuad((i - 1) * perPoint, i * perPoint, getOutlineB(i) * perPoint, getOutlineB(i - 1) * perPoint);

        if (!antiAliased)
        {
            for (int i = 0; i < numOutline; i++)
                addVertex(getOutlinePoint(i), getUV(getOutlinePoint(i)), color);
        }
        else
        {
            // Normals of the outline's sides, pointing out of the strip. Side i goes from point i to the next one.
            temporaryPoints.Clear();
            temporaryPoints.Insert(numOutline, FVec2());
            FVec2* normals = temporaryPoints.Data();

            FVec2 lastNormal;
            for (int i = 0; i < numOutline * 2; i++) // twice, so that the first sides can also copy from the last ones
            {
                const int side = i % numOutline;
                const FVec2 from = getOutlinePoint(side), to = getOutlinePoint((side + 1) % numOutline);
                if (from != to)
                {
                    const FVec2 direction = (to - from).GetNormalized();
                    lastNormal = area > 0.0f ? FVec2(direction.y, -direction.x) : FVec2(-direction.y, direction.x);
                }
                normals[side] = lastNormal;
            }

            const u32 transparentColor = color & ~ColorAlphaMask;

            for (int i = 0; i < numOutline; i++)
            {
                const int previous = i == 0 ? numOutline - 1 : i - 1;

                // Longer at a corner, to keep the soft edge equally wide. Limited, or a sharp spike would get a long soft tip.
                FVec2 outwards = (normals[previous] + normals[i]) * 0.5f;
                outwards = outwards / FMath::Max(FVec2::Dot(outwards, outwards), 0.25f) * (fringeScale * 0.5f);

                // A thinner strip is fainter instead, and its two sides must not pass each other.
                const f32 coverage = stripColumns[i < numColumns ? i : getOutlineB(i)].Coverage;
                const u32 alpha = (u32)((f32)(color >> 24) * coverage + 0.5f);

                const FVec2 point = getOutlinePoint(i);
                const FVec2 uv = getUV(point);
                addVertex(point - outwards * coverage, uv, transparentColor | (alpha << 24));
                addVertex(point + outwards, uv, transparentColor);

                const int next = (i + 1) % numOutline;
                addQuad(i * 2, next * 2, next * 2 + 1, i * 2 + 1);
            }
        }

        vertexCurrentIdx += vertexCount;
        drawCmd.IndexCount += indexCount;
    }

    void FUIDrawList::AddQuad(const FRect& rect, FVec2 uvMin, FVec2 uvMax, u32 color, u32 drawItemIndex)
    {
        ZoneScoped;

        const int indexCount = 6;
        const int vertexCount = 4;
        
        FUIDrawCmd& drawCmd = AcquireDrawCmd();

        PrimReserve(vertexCount, indexCount);

        FVec2 topLeft     = FVec2(rect.left,  rect.top);
        FVec2 topRight    = FVec2(rect.right, rect.top);
        FVec2 bottomRight = FVec2(rect.right, rect.bottom);
        FVec2 bottomLeft  = FVec2(rect.left,  rect.bottom);

        FVec2 topLeftUV = uvMin;
        FVec2 topRightUV = FVec2(uvMax.x, uvMin.y);
        FVec2 bottomRightUV = uvMax;
        FVec2 bottomLeftUV = FVec2(uvMin.x, uvMax.y);

        vertexWritePtr[0].pos = topLeft; vertexWritePtr[0].uv = topLeftUV; vertexWritePtr[0].color = color; vertexWritePtr[0].drawItemIndex = drawItemIndex;
        vertexWritePtr[1].pos = topRight; vertexWritePtr[1].uv = topRightUV; vertexWritePtr[1].color = color; vertexWritePtr[1].drawItemIndex = drawItemIndex;
        vertexWritePtr[2].pos = bottomRight; vertexWritePtr[2].uv = bottomRightUV; vertexWritePtr[2].color = color; vertexWritePtr[2].drawItemIndex = drawItemIndex;
        vertexWritePtr[3].pos = bottomLeft; vertexWritePtr[3].uv = bottomLeftUV; vertexWritePtr[3].color = color; vertexWritePtr[3].drawItemIndex = drawItemIndex;

        indexWritePtr[0] = (FUIIndex)(vertexCurrentIdx);
        indexWritePtr[1] = (FUIIndex)(vertexCurrentIdx + 2);
        indexWritePtr[2] = (FUIIndex)(vertexCurrentIdx + 3);

        indexWritePtr[3] = (FUIIndex)(vertexCurrentIdx);
        indexWritePtr[4] = (FUIIndex)(vertexCurrentIdx + 1);
        indexWritePtr[5] = (FUIIndex)(vertexCurrentIdx + 2);

        vertexWritePtr += vertexCount;
        indexWritePtr += indexCount;

        vertexCurrentIdx += vertexCount;
        drawCmd.IndexCount += indexCount;
    }

    void FUIDrawList::AddQuadPoints(FVec2 tl, FVec2 tr, FVec2 br, FVec2 bl, FVec2 uvMin, FVec2 uvMax, u32 color, u32 drawItemIndex)
    {
        ZoneScoped;

        const int indexCount = 6;
        const int vertexCount = 4;

        FUIDrawCmd& drawCmd = AcquireDrawCmd();

        PrimReserve(vertexCount, indexCount);

        FVec2 topLeftUV     = uvMin;
        FVec2 topRightUV    = FVec2(uvMax.x, uvMin.y);
        FVec2 bottomRightUV = uvMax;
        FVec2 bottomLeftUV  = FVec2(uvMin.x, uvMax.y);

        vertexWritePtr[0].pos = tl; vertexWritePtr[0].uv = topLeftUV;     vertexWritePtr[0].color = color; vertexWritePtr[0].drawItemIndex = drawItemIndex;
        vertexWritePtr[1].pos = tr; vertexWritePtr[1].uv = topRightUV;    vertexWritePtr[1].color = color; vertexWritePtr[1].drawItemIndex = drawItemIndex;
        vertexWritePtr[2].pos = br; vertexWritePtr[2].uv = bottomRightUV; vertexWritePtr[2].color = color; vertexWritePtr[2].drawItemIndex = drawItemIndex;
        vertexWritePtr[3].pos = bl; vertexWritePtr[3].uv = bottomLeftUV;  vertexWritePtr[3].color = color; vertexWritePtr[3].drawItemIndex = drawItemIndex;

        indexWritePtr[0] = (FUIIndex)(vertexCurrentIdx);
        indexWritePtr[1] = (FUIIndex)(vertexCurrentIdx + 2);
        indexWritePtr[2] = (FUIIndex)(vertexCurrentIdx + 3);

        indexWritePtr[3] = (FUIIndex)(vertexCurrentIdx);
        indexWritePtr[4] = (FUIIndex)(vertexCurrentIdx + 1);
        indexWritePtr[5] = (FUIIndex)(vertexCurrentIdx + 2);

        vertexWritePtr += vertexCount;
        indexWritePtr += indexCount;

        vertexCurrentIdx += vertexCount;
        drawCmd.IndexCount += indexCount;
    }

}
