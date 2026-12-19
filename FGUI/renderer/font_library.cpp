//
// FGUI - FreeType font rasterization
//

#include "font_library.hpp"
#include "../internal/definitions.hpp"
#include "../platform.hpp"

#include <algorithm>
#include <cctype>
#include <ft2build.h>
#include FT_FREETYPE_H

namespace FGUI
{
  namespace
  {
    bool TryOpenFace(FT_Library library, const char *path, FT_Face &face)
    {
      return path && path[0] != '\0' && FT_New_Face(library, path, 0, &face) == 0;
    }

    bool OpenDefaultFace(FT_Library library, const std::string &family, bool bold, FT_Face &face)
    {
      face = nullptr;

      const std::string directory = FontDirectory();
      if (directory.empty())
      {
        return false;
      }

      const auto matchFamily = [&](const char *needle, const char *regular, const char *boldFile) -> bool {
        if (family.size() < 3)
        {
          return false;
        }

        std::string lower = family;
        for (char &ch : lower)
        {
          ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }

        if (lower.find(needle) == std::string::npos)
        {
          return false;
        }

        const char *file = bold ? boldFile : regular;
        const std::string path = directory + "\\" + file;
        return TryOpenFace(library, path.c_str(), face);
      };

      if (matchFamily("tahoma", "tahoma.ttf", "tahomabd.ttf") || matchFamily("segoe", "segoeui.ttf", "segoeuib.ttf") || matchFamily("arial", "arial.ttf", "arialbd.ttf"))
      {
        return true;
      }

      const char *files[] = {
          bold ? "tahomabd.ttf" : "tahoma.ttf",
          bold ? "segoeuib.ttf" : "segoeui.ttf",
          bold ? "arialbd.ttf" : "arial.ttf",
      };

      for (const char *file : files)
      {
        const std::string path = directory + "\\" + file;
        if (TryOpenFace(library, path.c_str(), face))
        {
          return true;
        }
      }

      return false;
    }
  } // namespace
  struct CFontLibrary::Impl
  {
    FT_Library library = nullptr;
    std::vector<FontFace> fonts;
  };

  CFontLibrary::CFontLibrary() : m_impl(new Impl())
  {
    m_impl->fonts.push_back({});
  }

  CFontLibrary::~CFontLibrary()
  {
    Shutdown();
    delete m_impl;
    m_impl = nullptr;
  }

  bool CFontLibrary::Initialize()
  {
    if (!m_impl)
    {
      return false;
    }

    if (m_impl->library)
    {
      return true;
    }

    return FT_Init_FreeType(&m_impl->library) == 0;
  }

  void CFontLibrary::Shutdown()
  {
    if (!m_impl)
    {
      return;
    }

    for (std::size_t index = 1; index < m_impl->fonts.size(); ++index)
    {
      FontFace &face = m_impl->fonts[index];
      if (face.nativeFace)
      {
        FT_Done_Face(static_cast<FT_Face>(face.nativeFace));
        face.nativeFace = nullptr;
      }
    }

    m_impl->fonts.clear();
    m_impl->fonts.push_back({});

    if (m_impl->library)
    {
      FT_Done_FreeType(m_impl->library);
      m_impl->library = nullptr;
    }
  }

  std::uint32_t CFontLibrary::DecodeUtf8(const std::string &text, std::size_t &index)
  {
    if (index >= text.size())
    {
      return 0;
    }

    const unsigned char byte = static_cast<unsigned char>(text[index++]);
    if (byte < 0x80)
    {
      return byte;
    }

    std::uint32_t codepoint = 0;
    int extra = 0;
    if ((byte & 0xE0) == 0xC0)
    {
      codepoint = byte & 0x1F;
      extra = 1;
    }
    else if ((byte & 0xF0) == 0xE0)
    {
      codepoint = byte & 0x0F;
      extra = 2;
    }
    else if ((byte & 0xF8) == 0xF0)
    {
      codepoint = byte & 0x07;
      extra = 3;
    }
    else
    {
      return '?';
    }

    for (int step = 0; step < extra; ++step)
    {
      if (index >= text.size())
      {
        return '?';
      }

      const unsigned char next = static_cast<unsigned char>(text[index++]);
      if ((next & 0xC0) != 0x80)
      {
        return '?';
      }

      codepoint = (codepoint << 6) | (next & 0x3F);
    }

    return codepoint;
  }

  bool CFontLibrary::CreateFont(FONT &font, const std::string &family, int size, bool bold, int flags)
  {
    font = 0;
    if (!m_impl || !Initialize())
    {
      return false;
    }

    size = std::max(size, 1);
    for (std::size_t index = 1; index < m_impl->fonts.size(); ++index)
    {
      const FontFace &existing = m_impl->fonts[index];
      if (existing.family == family && static_cast<int>(existing.size) == size && existing.flags == flags && existing.bold == bold)
      {
        font = static_cast<FONT>(index);
        return true;
      }
    }

    FT_Face ftFace = nullptr;
    if (!OpenDefaultFace(m_impl->library, family, bold, ftFace))
    {
      return false;
    }

    FT_Set_Pixel_Sizes(ftFace, 0, static_cast<FT_UInt>(size));

    FontFace data;
    data.nativeFace = ftFace;
    data.size = static_cast<float>(size);
    data.family = family.empty() ? "default" : family;
    data.flags = flags;
    data.bold = bold;
    data.ascent = static_cast<float>(ftFace->size->metrics.ascender) / 64.f;
    data.lineHeight = static_cast<float>(ftFace->size->metrics.height) / 64.f;
    if (data.lineHeight < 1.f)
    {
      data.lineHeight = data.size;
    }

    m_impl->fonts.push_back(std::move(data));
    font = static_cast<FONT>(m_impl->fonts.size() - 1);
    return true;
  }

  FontFace *CFontLibrary::GetFace(FONT font)
  {
    if (!m_impl || font == 0 || font >= m_impl->fonts.size())
    {
      return nullptr;
    }

    return &m_impl->fonts[font];
  }

  const FontFace *CFontLibrary::GetFace(FONT font) const
  {
    if (!m_impl || font == 0 || font >= m_impl->fonts.size())
    {
      return nullptr;
    }

    return &m_impl->fonts[font];
  }

  bool CFontLibrary::RasterizeGlyph(FONT font, std::uint32_t codepoint, FontGlyphBitmap &out)
  {
    out = {};
    FontFace *face = GetFace(font);
    if (!face || !face->nativeFace)
    {
      return false;
    }

    FT_Face ftFace = static_cast<FT_Face>(face->nativeFace);
  if (FT_Set_Pixel_Sizes(ftFace, 0, static_cast<FT_UInt>(face->size)) != 0)
    {
      return false;
    }

    FT_Matrix matrix = {};
    matrix.xx = 0x10000L;
    matrix.yy = 0x10000L;
    if ((face->flags & static_cast<int>(FONT_FLAG::ITALIC)) != 0)
    {
      matrix.xy = 0x5800L;
    }

    FT_Set_Transform(ftFace, &matrix, nullptr);

    const FT_UInt glyphIndex = FT_Get_Char_Index(ftFace, codepoint);
    if (glyphIndex == 0 && codepoint != '?')
    {
      return RasterizeGlyph(font, '?', out);
    }

    if (FT_Load_Glyph(ftFace, glyphIndex, FT_LOAD_DEFAULT) != 0)
    {
      return false;
    }

    FT_GlyphSlot slot = ftFace->glyph;
    if (FT_Render_Glyph(slot, FT_RENDER_MODE_NORMAL) != 0)
    {
      return false;
    }
    out.width = static_cast<int>(slot->bitmap.width);
    out.height = static_cast<int>(slot->bitmap.rows);
    out.bearingX = static_cast<float>(slot->bitmap_left);
    // Screen Y grows downward; FreeType's bitmap_top is upward from the baseline.
    out.bearingY = -static_cast<float>(slot->bitmap_top);
    out.advance = static_cast<float>(slot->advance.x) / 64.f;

    if (out.width <= 0 || out.height <= 0)
    {
      return true;
    }

    out.alpha.resize(static_cast<std::size_t>(out.width) * static_cast<std::size_t>(out.height));
    for (int row = 0; row < out.height; ++row)
    {
      for (int column = 0; column < out.width; ++column)
      {
        out.alpha[static_cast<std::size_t>(row) * out.width + column] = slot->bitmap.buffer[static_cast<std::size_t>(row) * slot->bitmap.pitch + column];
      }
    }

    return true;
  }

} // namespace FGUI