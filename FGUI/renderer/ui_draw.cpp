//
// FGUI - shared immediate-mode draw API
//

#include "ui_draw.hpp"

#include <cmath>

namespace FGUI::UiDraw
{
  namespace
  {
    void CacheGlyph(Gpu &gpu, FONT font, std::uint32_t codepoint)
    {
      const UiCpu::Glyph &glyph = UiCpu::EnsureGlyph(gpu.state, font, codepoint, true);
      if (glyph.page >= 0)
      {
        EnsureAtlasPage(gpu, glyph.page);
      }
    }

    void CacheAllPages(Gpu &gpu)
    {
      for (int pageIndex = 0; pageIndex < static_cast<int>(gpu.state.pages.size()); ++pageIndex)
      {
        EnsureAtlasPage(gpu, pageIndex);
      }
    }
  } // namespace

  void CreateFont(Gpu &gpu, FONT &font, const std::string &family, int size, bool bold, int flags)
  {
    font = 0;
    if (!gpu.state.fonts.CreateFont(font, family, size, bold, flags))
    {
      return;
    }

    for (std::uint32_t codepoint = 32; codepoint < 127; ++codepoint)
    {
      CacheGlyph(gpu, font, codepoint);
    }

    CacheAllPages(gpu);
  }

  DIMENSION GetTextSize(Gpu &gpu, FONT font, const std::string &text)
  {
    FontFace *face = gpu.state.fonts.GetFace(font);
    if (!face)
    {
      return {0, 0};
    }

    float width = 0.f;
    float maxWidth = 0.f;
    int lines = 1;

    for (std::size_t index = 0; index < text.size();)
    {
      const std::uint32_t codepoint = CFontLibrary::DecodeUtf8(text, index);
      if (codepoint == '\n')
      {
        maxWidth = std::max(maxWidth, width);
        width = 0.f;
        ++lines;
        continue;
      }

      if (codepoint == '\r')
      {
        continue;
      }

      const UiCpu::Glyph &glyph = UiCpu::EnsureGlyph(gpu.state, font, codepoint, false);
      width += glyph.advance;
    }

    maxWidth = std::max(maxWidth, width);
    return {static_cast<int>(std::ceil(maxWidth)), static_cast<int>(std::ceil(face->lineHeight * static_cast<float>(lines)))};
  }

  void Rectangle(Gpu &gpu, int x, int y, int width, int height, COLOR color)
  {
    if (!gpu.state.inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    if (gpu.uploadDirty)
    {
      gpu.uploadDirty();
    }
    if (gpu.useSrv)
    {
      gpu.useSrv(0);
    }
    UiCpu::Quad(gpu.state, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.f, 0.f, 1.f, 1.f, UiCpu::PackColor(color));
  }

  void Outline(Gpu &gpu, int x, int y, int width, int height, COLOR color)
  {
    if (width <= 0 || height <= 0)
    {
      return;
    }

    Rectangle(gpu, x, y, width, 1, color);
    Rectangle(gpu, x, y + height - 1, width, 1, color);
    Rectangle(gpu, x, y, 1, height, color);
    Rectangle(gpu, x + width - 1, y, 1, height, color);
  }

  void Gradient(Gpu &gpu, int x, int y, int width, int height, COLOR first, COLOR second, bool horizontal)
  {
    if (!gpu.state.inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    const std::uint32_t a = UiCpu::PackColor(first);
    const std::uint32_t b = UiCpu::PackColor(second);
    if (gpu.uploadDirty)
    {
      gpu.uploadDirty();
    }
    if (gpu.useSrv)
    {
      gpu.useSrv(0);
    }

    if (horizontal)
    {
      UiCpu::ColoredQuad(gpu.state, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, b, b, a);
    }
    else
    {
      UiCpu::ColoredQuad(gpu.state, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, a, b, b);
    }
  }

  void RoundedRectangle(Gpu &gpu, int x, int y, int width, int height, int radius, COLOR color, bool glass, int corners)
  {
    if (!gpu.state.inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    if (gpu.uploadDirty)
    {
      gpu.uploadDirty();
    }
    if (gpu.useSrv)
    {
      gpu.useSrv(0);
    }
    const float mode = (glass ? 2.f : 0.f) + static_cast<float>(corners) * 10.f;
    UiCpu::Quad(gpu.state, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.f, 0.f, 1.f, 1.f, UiCpu::PackColor(color), static_cast<float>(radius), mode);
  }

  void RoundedGradient(Gpu &gpu, int x, int y, int width, int height, int radius, COLOR first, COLOR second, bool horizontal, bool glass, int corners)
  {
    if (!gpu.state.inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    const std::uint32_t a = UiCpu::PackColor(first);
    const std::uint32_t b = UiCpu::PackColor(second);
    const float mode = (glass ? 2.f : 0.f) + static_cast<float>(corners) * 10.f;
    if (gpu.uploadDirty)
    {
      gpu.uploadDirty();
    }
    if (gpu.useSrv)
    {
      gpu.useSrv(0);
    }

    if (horizontal)
    {
      UiCpu::ColoredQuad(gpu.state, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, b, b, a, static_cast<float>(radius), mode);
    }
    else
    {
      UiCpu::ColoredQuad(gpu.state, static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, a, b, b, static_cast<float>(radius), mode);
    }
  }

  void Line(Gpu &gpu, int x1, int y1, int x2, int y2, COLOR color)
  {
    if (!gpu.state.inFrame)
    {
      return;
    }

    const float dx = static_cast<float>(x2 - x1);
    const float dy = static_cast<float>(y2 - y1);
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.5f)
    {
      Rectangle(gpu, x1, y1, 1, 1, color);
      return;
    }

    const float px = -dy / length * 0.5f;
    const float py = dx / length * 0.5f;
    const float x1f = static_cast<float>(x1);
    const float y1f = static_cast<float>(y1);
    const float x2f = static_cast<float>(x2);
    const float y2f = static_cast<float>(y2);
    const std::uint32_t packed = UiCpu::PackColor(color);

    if (gpu.uploadDirty)
    {
      gpu.uploadDirty();
    }
    if (gpu.useSrv)
    {
      gpu.useSrv(0);
    }
    if (gpu.flush && gpu.state.batch.size() + 6 > UiCpu::kMaxVertices)
    {
      gpu.flush();
    }

    const UiCpu::Vertex corners[4] = {
        {x1f + px, y1f + py, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
        {x1f - px, y1f - py, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
        {x2f - px, y2f - py, 1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
        {x2f + px, y2f + py, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
    };
    UiCpu::PushQuad(gpu.state, corners);
  }

  void Text(Gpu &gpu, int x, int y, FONT font, COLOR color, const std::string &text)
  {
    FontFace *face = gpu.state.fonts.GetFace(font);
    if (!gpu.state.inFrame || !face || text.empty())
    {
      return;
    }

    std::vector<std::uint32_t> codepoints;
    codepoints.reserve(text.size());
    for (std::size_t index = 0; index < text.size();)
    {
      codepoints.push_back(CFontLibrary::DecodeUtf8(text, index));
    }

    for (std::uint32_t codepoint : codepoints)
    {
      if (codepoint != '\n' && codepoint != '\r')
      {
        CacheGlyph(gpu, font, codepoint);
      }
    }

    if (gpu.uploadDirty)
    {
      gpu.uploadDirty();
    }

    const bool outline = (face->flags & static_cast<int>(FONT_FLAG::OUTLINE)) != 0;
    const bool underline = (face->flags & static_cast<int>(FONT_FLAG::UNDERLINE)) != 0;
    const std::uint32_t packed = UiCpu::PackColor(color);
    const std::uint32_t outlinePacked = UiCpu::PackColor(COLOR(0, 0, 0, color.m_ucAlpha));

    float penX = static_cast<float>(x);
    float baseline = static_cast<float>(y) + face->ascent;
    float lineStartX = penX;

    auto drawGlyph = [&](const UiCpu::Glyph &glyph, float atX, float atBaseline, std::uint32_t glyphColor) {
      if (glyph.width <= 0.f || glyph.page < 0 || glyph.page >= static_cast<int>(gpu.state.pages.size()))
      {
        return;
      }

      if (gpu.useSrv)
      {
        gpu.useSrv(gpu.state.pages[glyph.page].srv);
      }
      UiCpu::Quad(gpu.state, atX + glyph.bearingX, atBaseline + glyph.bearingY, glyph.width, glyph.height, glyph.u0, glyph.v0, glyph.u1, glyph.v1, glyphColor);
    };

    for (std::uint32_t codepoint : codepoints)
    {
      if (codepoint == '\n')
      {
        if (underline)
        {
          const float thickness = std::max(1.f, face->size * 0.07f);
          const float underlineY = baseline + std::max(1.f, face->size * 0.12f);
          if (gpu.useSrv)
          {
            gpu.useSrv(0);
          }
          UiCpu::Quad(gpu.state, lineStartX, underlineY, std::max(1.f, penX - lineStartX), thickness, 0.f, 0.f, 1.f, 1.f, packed);
        }

        penX = static_cast<float>(x);
        lineStartX = penX;
        baseline += face->lineHeight;
        continue;
      }

      if (codepoint == '\r')
      {
        continue;
      }

      const auto found = face->glyphs.find(codepoint);
      if (found == face->glyphs.end())
      {
        continue;
      }

      const UiCpu::Glyph &glyph = found->second;
      if (outline)
      {
        static const float offsets[][2] = {{-1.f, 0.f}, {1.f, 0.f}, {0.f, -1.f}, {0.f, 1.f}, {-1.f, -1.f}, {1.f, -1.f}, {-1.f, 1.f}, {1.f, 1.f}};
        for (const auto &offset : offsets)
        {
          drawGlyph(glyph, penX + offset[0], baseline + offset[1], outlinePacked);
        }
      }

      drawGlyph(glyph, penX, baseline, packed);
      penX += glyph.advance;
    }

    if (underline)
    {
      const float thickness = std::max(1.f, face->size * 0.07f);
      const float underlineY = baseline + std::max(1.f, face->size * 0.12f);
      if (gpu.useSrv)
      {
        gpu.useSrv(0);
      }
      UiCpu::Quad(gpu.state, lineStartX, underlineY, std::max(1.f, penX - lineStartX), thickness, 0.f, 0.f, 1.f, 1.f, packed);
    }
  }

  void PushClip(Gpu &gpu, int x, int y, int width, int height)
  {
    if (!gpu.state.inFrame || gpu.state.clipDepth >= 8)
    {
      return;
    }

    if (gpu.flush)
    {
      gpu.flush();
    }

    const UiCpu::ClipRect next = UiCpu::IntersectClip(gpu.state, x, y, width, height);
    gpu.state.clipStack[gpu.state.clipDepth++] = next;
    if (gpu.pushClipScissor)
    {
      gpu.pushClipScissor(next);
    }
  }

  void PopClip(Gpu &gpu)
  {
    if (!gpu.state.inFrame || gpu.state.clipDepth <= 0)
    {
      return;
    }

    if (gpu.flush)
    {
      gpu.flush();
    }

    --gpu.state.clipDepth;
    if (gpu.popClipScissor)
    {
      gpu.popClipScissor();
    }
  }

} // namespace FGUI::UiDraw