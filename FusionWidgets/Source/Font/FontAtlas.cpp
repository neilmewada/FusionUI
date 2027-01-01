#include "Fusion/Widgets.h"
#include "Fusion/Resources.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{
    static constexpr u32 kEnglishCodePoints[] = {
        // Printable ASCII: space through tilde (32–126)
        32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,   // space ! " # $ % & ' ( ) * + , - . /
        48,49,50,51,52,53,54,55,56,57,                      // 0–9
        58,59,60,61,62,63,64,                               // : ; < = > ? @
        65,66,67,68,69,70,71,72,73,74,75,76,77,             // A–M
        78,79,80,81,82,83,84,85,86,87,88,89,90,             // N–Z
        91,92,93,94,95,96,                                  // [ \ ] ^ _ `
        97,98,99,100,101,102,103,104,105,106,107,108,109,   // a–m
        110,111,112,113,114,115,116,117,118,119,120,121,122,// n–z
        123,124,125,126,                                    // { | } ~
    };

    FFontAtlas::FFontAtlas(Ref<FApplicationInstance> applicationInstance)
        : m_ApplicationInstance(applicationInstance)
    {
        IFRenderBackend* renderBackend = applicationInstance->GetRenderBackend();

        FT_Init_FreeType(&m_FtLibrary);

        m_AtlasHandle = renderBackend->CreateLayeredAtlas(true, kAtlasSize, 1);
    }

    FFontAtlas::~FFontAtlas()
    {
        Shutdown();
    }

    void FFontAtlas::Initialize()
    {
        const Resources::FResource* regular = Resources::Find("embed:/Fonts/Roboto-Regular.ttf");
        FUSION_ASSERT(regular != nullptr, "Failed to find required resource: /Fonts/Roboto-Regular.ttf");

        const Resources::FResource* bold = Resources::Find("embed:/Fonts/Roboto-Bold.ttf");
        FUSION_ASSERT(bold != nullptr, "Failed to find required resource: /Fonts/Roboto-Bold.ttf");

        m_AtlasImageLayers.Add(new FAtlasImageLayer);
        m_CurLayerIndex = 0;

        LoadFace(FFont::kDefaultFamilyName, EFontWeight::Regular, EFontStyle::Normal,
                 regular->Data, regular->Size);
        LoadFace(FFont::kDefaultFamilyName, EFontWeight::Bold, EFontStyle::Normal,
                 bold->Data, bold->Size);

        LoadGlyphs({.Family = FFont::kDefaultFamilyName, .Weight = EFontWeight::Regular, .Style = EFontStyle::Normal},
            kEnglishCodePoints, FUSION_COUNT(kEnglishCodePoints));
    }

    void FFontAtlas::Shutdown()
    {
        if (!m_FtLibrary)
            return;

        for (auto [_, face] : m_FontFaces)
        {
            FT_Done_Face(face.Face);
        }
        m_FontFaces.Clear();

        FT_Done_FreeType(m_FtLibrary);
        m_FtLibrary = nullptr;

        if (Ref<FApplicationInstance> applicationInstance = m_ApplicationInstance.Lock())
        {
            applicationInstance->GetRenderBackend()->DestroyAtlas(m_AtlasHandle);
            m_AtlasHandle = {};
        }
    }

    void FFontAtlas::LoadFace(FName familyName, EFontWeight weight, EFontStyle style, const u8* data, SizeT dataSize)
    {
        FFontFaceKey key = { familyName, weight, style };

        if (m_FontFaces.Contains(key))
            return;

        FT_Face ftFace = nullptr;
        FT_New_Memory_Face(m_FtLibrary, data, (FT_Long)dataSize, 0, &ftFace);
        if (ftFace == nullptr)
            return;

        FFontFace face{
            .Key = key,
            .Face = ftFace
        };

        m_FontFaces[key] = face;
    }

    FFontAtlas::FFontFaceKey FFontAtlas::ResolveFace(const FFont& font)
    {
        const FFontFaceKey key = { font.GetFamily(), font.GetWeight(), font.GetStyle() };

        if (m_FontFaces.Contains(key) || !key.Family.IsValid())
            return key;

        if (!m_WarnedFaces.Contains(key))
        {
            m_WarnedFaces.Add(key);
            FUSION_LOG_WARNING("FontAtlas", "Font '{}' with weight {}{} is not loaded. Using another one instead.",
                key.Family, (u32)key.Weight, key.Style == EFontStyle::Italic ? " italic" : "");
        }

        // Heavy text should still stand out.
        const EFontWeight closestWeight = key.Weight >= EFontWeight::SemiBold ? EFontWeight::Bold : EFontWeight::Regular;

        // Not italic is better than not bold, and both are better than another family.
        for (const FName& family : { key.Family, FName(FFont::kDefaultFamilyName) })
        {
            for (EFontWeight weight : { key.Weight, closestWeight, EFontWeight::Regular })
            {
                const FFontFaceKey fallback = { family, weight, EFontStyle::Normal };
                if (m_FontFaces.Contains(fallback))
                    return fallback;
            }
        }

        return key;
    }

    FFontMetrics FFontAtlas::GetScaledMetrics(const FFont& font)
    {
        auto it = m_FontFaces.Find(ResolveFace(font));

        if (it == m_FontFaces.End())
            return {};

        return it->second.GetScaledMetrics(font.GetPointSize());
    }

    FGlyph FFontAtlas::FindOrAddGlyph(const FFont& font, u32 codePoint)
    {
        ZoneScoped;

        const FFontFaceKey face = ResolveFace(font);
        const FFontGlyphKey glyphKey = { .Family = face.Family, .Weight = face.Weight, .Style = face.Style, .CodePoint = codePoint };

        auto it = m_Glyphs.Find(glyphKey);

        if (it == m_Glyphs.End())
        {
            LoadGlyphs(face, &codePoint, 1);

            it = m_Glyphs.Find(glyphKey);

            return it != m_Glyphs.End() ? it->second : FGlyph();
        }

        return it->second;
    }

    SizeT FFontAtlas::FFontFaceKey::GetHash() const
    {
        SizeT hash = Family.GetHash();
        CombineHash(hash, (std::underlying_type_t<decltype(Weight)>)Weight);
        CombineHash(hash, (std::underlying_type_t<decltype(Style)>)Style);
        return hash;
    }

    SizeT FFontAtlas::FFontGlyphKey::GetHash() const
    {
        SizeT hash = Family.GetHash();
        CombineHash(hash, (std::underlying_type_t<decltype(Weight)>)Weight);
        CombineHash(hash, (std::underlying_type_t<decltype(Style)>)Style);
        CombineHash(hash, CodePoint);
        return hash;
    }

    bool FFontAtlas::FAtlasImageLayer::TryInsertGlyph(FVec2i glyphSize, int& outX, int& outY)
    {
        int bestRowIndex = -1;
        int bestRowHeight = INT_MAX;

        if (Rows.IsEmpty())
        {
            Rows.Add({ .X = glyphSize.width, .Y = 0, .Height = glyphSize.height });
            outX = 0;
            outY = 0;
            return true;
        }

        for (int i = 0; i < Rows.Size(); i++)
        {
            int x = Rows[i].X;
            int y = Rows[i].Y;

            // Check if the glyph fits at this position
            if (x + glyphSize.width <= kAtlasSize && y + glyphSize.height <= kAtlasSize)
            {
                if (Rows[i].Height >= glyphSize.height && Rows[i].Height < bestRowHeight)
                {
                    bestRowHeight = Rows[i].Height;
                    bestRowIndex = i;
                }
            }
        }

        if (bestRowIndex == -1)
        {
            FRowSegment lastRow = Rows.Last();
            if (lastRow.Y + lastRow.Height + glyphSize.height > kAtlasSize)
            {
                return false;
            }

            Rows.Add({ .X = glyphSize.width, .Y = lastRow.Y + lastRow.Height, .Height = glyphSize.height });

            outX = 0;
            outY = Rows.Last().Y;

            return true;
        }

        outX = Rows[bestRowIndex].X;
        outY = Rows[bestRowIndex].Y;

        Rows[bestRowIndex].X += glyphSize.width;

        return true;
    }

    void FFontAtlas::LoadGlyphs(FFontFaceKey key, const u32* codePoints, SizeT numCodePoints)
    {
        Ref<FApplicationInstance> application = m_ApplicationInstance.Lock();
        if (!application)
            return;
        IFRenderBackend* renderBackend = application->GetRenderBackend();

        auto it = m_FontFaces.Find(key);
        if (it == m_FontFaces.End())
            return;

        FFontFace face = it->second;

        FT_Set_Pixel_Sizes(face.Face, 0, kSdfRenderSize);

        for (int i = 0; i < numCodePoints; i++)
        {
            const u32 codePoint = codePoints[i];

            FT_UInt glyphIndex = FT_Get_Char_Index(face.Face, codePoint);
            if (glyphIndex == 0)
                continue;

            if (FT_Load_Glyph(face.Face, glyphIndex, FT_LOAD_RENDER) != 0)
                continue;
            if (FT_Render_Glyph(face.Face->glyph, FT_RENDER_MODE_SDF) != 0)
                continue;

            FT_GlyphSlot slot = face.Face->glyph;

            FT_Bitmap& bitmap = slot->bitmap;

            FGlyph glyph{};
            glyph.CodePoint = codePoint;
            glyph.AtlasSize = kAtlasSize;
            glyph.Width = bitmap.width;
            glyph.Height = bitmap.rows;
            glyph.BearingX = slot->bitmap_left;
            glyph.BearingY = slot->bitmap_top;
            glyph.Advance = slot->advance.x >> 6;

            u8* pixels = bitmap.buffer;

            FVec2i glyphRectSize = FVec2i(glyph.Width + kSdfPadding, glyph.Height + kSdfPadding);
            int outX = 0, outY = 0;

            if (!m_AtlasImageLayers[m_CurLayerIndex]->TryInsertGlyph(glyphRectSize, outX, outY))
            {
                if (m_CurLayerIndex + 1 >= (int)kMaxLayers)
                {
                    // FIXME: Need a better way to clear unused font glyphs. (for future)
                    if (!m_LoggedAtlasFull)
                    {
                        FUSION_LOG_WARNING("FontAtlas", "Failed to add a new glyph. Reached max capacity of font atlas layers: {}", kMaxLayers);
                        m_LoggedAtlasFull = true;
                    }

                    // Remember the failure, or this glyph is rendered again on every lookup.
                    m_Glyphs.Add({ .Family = key.Family, .Weight = key.Weight, .Style = key.Style, .CodePoint = codePoint }, FGlyph());
                    return;
                }

                m_AtlasImageLayers.Add(new FAtlasImageLayer);
                m_CurLayerIndex++;

                renderBackend->GrowLayeredAtlas(m_AtlasHandle, (u32)m_AtlasImageLayers.Size());

                if (!m_AtlasImageLayers[m_CurLayerIndex]->TryInsertGlyph(glyphRectSize, outX, outY))
                {
                    FUSION_LOG_WARNING("FontAtlas", "Could not add a glyph to an empty atlas. The glyph is probably way too big for the atlas.");
                    return;
                }
            }

            outX += kSdfPadding / 2;
            outY += kSdfPadding / 2;

            glyph.AtlasLayerIndex = m_CurLayerIndex;
            glyph.X = outX;
            glyph.Y = outY;

            m_Glyphs.Add({ .Family = key.Family, .Weight = key.Weight, .Style = key.Style, .CodePoint = codePoint }, glyph);

            if (pixels != nullptr)
            {
                renderBackend->UploadAtlasRegionAsync(m_AtlasHandle, m_CurLayerIndex,
                    FVec2i(outX, outY),
                    FVec2i(bitmap.width, bitmap.rows),
                    pixels, bitmap.pitch);
            }
        }
    }
} // namespace Fusion
