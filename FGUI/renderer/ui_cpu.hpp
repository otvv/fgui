//
// FGUI - CPU-side UI batching shared by GPU backends
//

#ifndef FGUI_UI_CPU_HH
#define FGUI_UI_CPU_HH

#include "font_library.hpp"
#include "../internal/definitions.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace FGUI
{
  namespace UiCpu
  {
    constexpr int kAtlas = 2048;
    constexpr int kMaxPages = 8;
    constexpr std::uint32_t kMaxVertices = 200000;

    struct Vertex
    {
      float x, y;
      float u, v;
      float lx, ly;
      float sx, sy;
      float radius;
      float shimmer;
      std::uint32_t color;
    };

    inline std::uint32_t PackColor(COLOR color)
    {
      return std::uint32_t(color.m_ucRed) | (std::uint32_t(color.m_ucGreen) << 8) | (std::uint32_t(color.m_ucBlue) << 16) | (std::uint32_t(color.m_ucAlpha) << 24);
    }

    struct AtlasPage
    {
      std::vector<std::uint8_t> pixels;
      int penX = 1;
      int penY = 1;
      int rowHeight = 0;
      int srv = 0;
      bool dirty = false;
      bool gpuReady = false;
    };

    struct ClipRect
    {
      int left;
      int top;
      int right;
      int bottom;
    };

    struct DrawState
    {
      CFontLibrary fonts;
      std::vector<AtlasPage> pages;
      std::vector<Vertex> batch;
      ClipRect clipStack[8] = {};
      int clipDepth = 0;
      int boundSrv = -1;
      unsigned int width = 0;
      unsigned int height = 0;
      bool inFrame = false;
    };

    inline void DropGpuPages(DrawState &state)
    {
      for (AtlasPage &page : state.pages)
      {
        page.gpuReady = false;
        page.dirty = !page.pixels.empty();
      }
      state.batch.clear();
      state.clipDepth = 0;
      state.boundSrv = -1;
      state.inFrame = false;
      state.width = 0;
      state.height = 0;
    }

    using Glyph = FontGlyph;

    inline bool Pack(DrawState &state, int glyphWidth, int glyphHeight, int &outX, int &outY, int &pageIndex, bool createGpuPage)
    {
      glyphWidth = std::max(glyphWidth, 1);
      glyphHeight = std::max(glyphHeight, 1);

      for (int attempt = 0; attempt < 2; ++attempt)
      {
        if (state.pages.empty())
        {
          AtlasPage page;
          page.pixels.assign(static_cast<std::size_t>(kAtlas) * kAtlas * 4, 0);
          page.srv = 1;
          state.pages.push_back(std::move(page));
          if (createGpuPage)
          {
            state.pages.back().gpuReady = false;
          }
        }

        AtlasPage &page = state.pages.back();
        if (page.penX + glyphWidth + 1 >= kAtlas)
        {
          page.penX = 1;
          page.penY += page.rowHeight + 1;
          page.rowHeight = 0;
        }

        if (page.penY + glyphHeight + 1 < kAtlas)
        {
          outX = page.penX;
          outY = page.penY;
          page.penX += glyphWidth + 1;
          page.rowHeight = std::max(page.rowHeight, glyphHeight);
          pageIndex = static_cast<int>(state.pages.size()) - 1;
          page.dirty = true;
          return true;
        }

        if (static_cast<int>(state.pages.size()) >= kMaxPages)
        {
          return false;
        }

        AtlasPage next;
        next.pixels.assign(static_cast<std::size_t>(kAtlas) * kAtlas * 4, 0);
        next.srv = static_cast<int>(state.pages.size()) + 1;
        state.pages.push_back(std::move(next));
      }

      return false;
    }

    inline Glyph &EnsureGlyph(DrawState &state, FONT font, std::uint32_t codepoint, bool createGpuPage)
    {
      FontFace *face = state.fonts.GetFace(font);
      static Glyph empty;
      if (!face)
      {
        return empty;
      }

      const auto found = face->glyphs.find(codepoint);
      if (found != face->glyphs.end())
      {
        return found->second;
      }

      Glyph glyph;
      FontGlyphBitmap bitmap;
      if (!state.fonts.RasterizeGlyph(font, codepoint, bitmap))
      {
        return face->glyphs.emplace(codepoint, glyph).first->second;
      }

      glyph.advance = bitmap.advance;
      const int glyphWidth = bitmap.width;
      const int glyphHeight = bitmap.height;

      if (glyphWidth > 0 && glyphHeight > 0)
      {
        int packedX = 0;
        int packedY = 0;
        int pageIndex = 0;
        if (Pack(state, glyphWidth, glyphHeight, packedX, packedY, pageIndex, createGpuPage))
        {
          AtlasPage &page = state.pages[pageIndex];
          for (int row = 0; row < glyphHeight; ++row)
          {
            for (int column = 0; column < glyphWidth; ++column)
            {
              const std::uint8_t coverage = bitmap.alpha[static_cast<std::size_t>(row) * glyphWidth + column];
              const std::size_t dest = ((static_cast<std::size_t>(packedY + row) * kAtlas) + (packedX + column)) * 4;
              page.pixels[dest + 0] = 255;
              page.pixels[dest + 1] = 255;
              page.pixels[dest + 2] = 255;
              page.pixels[dest + 3] = coverage;
            }
          }

          glyph.page = pageIndex;
          glyph.width = static_cast<float>(glyphWidth);
          glyph.height = static_cast<float>(glyphHeight);
          glyph.bearingX = bitmap.bearingX;
          glyph.bearingY = bitmap.bearingY;
          glyph.u0 = packedX / static_cast<float>(kAtlas);
          glyph.v0 = packedY / static_cast<float>(kAtlas);
          glyph.u1 = (packedX + glyphWidth) / static_cast<float>(kAtlas);
          glyph.v1 = (packedY + glyphHeight) / static_cast<float>(kAtlas);
        }
      }

      return face->glyphs.emplace(codepoint, glyph).first->second;
    }

    inline void PushQuad(DrawState &state, const Vertex corners[4])
    {
      state.batch.push_back(corners[0]);
      state.batch.push_back(corners[1]);
      state.batch.push_back(corners[2]);
      state.batch.push_back(corners[0]);
      state.batch.push_back(corners[2]);
      state.batch.push_back(corners[3]);
    }

    inline void Quad(DrawState &state, float x, float y, float w, float h, float u0, float v0, float u1, float v1, std::uint32_t color, float radius = 0.f, float shimmer = 0.f)
    {
      if (state.batch.size() + 6 > kMaxVertices)
      {
        return;
      }

      const bool effect = radius > 0.f || shimmer > 0.f;
      const float sx = effect ? w : 0.f;
      const float sy = effect ? h : 0.f;
      const float lx1 = effect ? 1.f : 0.f;
      const float ly1 = effect ? 1.f : 0.f;

      const Vertex corners[4] = {
          {x, y, u0, v0, 0.f, 0.f, sx, sy, radius, shimmer, color},
          {x + w, y, u1, v0, lx1, 0.f, sx, sy, radius, shimmer, color},
          {x + w, y + h, u1, v1, lx1, ly1, sx, sy, radius, shimmer, color},
          {x, y + h, u0, v1, 0.f, ly1, sx, sy, radius, shimmer, color},
      };
      PushQuad(state, corners);
    }

    inline void ColoredQuad(DrawState &state, float x, float y, float w, float h, std::uint32_t topLeft, std::uint32_t topRight, std::uint32_t bottomRight, std::uint32_t bottomLeft, float radius = 0.f, float shimmer = 0.f)
    {
      if (state.batch.size() + 6 > kMaxVertices)
      {
        return;
      }

      const bool effect = radius > 0.f || shimmer > 0.f;
      const float sx = effect ? w : 0.f;
      const float sy = effect ? h : 0.f;

      const Vertex corners[4] = {
          {x, y, 0.f, 0.f, 0.f, 0.f, sx, sy, radius, shimmer, topLeft},
          {x + w, y, 1.f, 0.f, effect ? 1.f : 0.f, 0.f, sx, sy, radius, shimmer, topRight},
          {x + w, y + h, 1.f, 1.f, effect ? 1.f : 0.f, effect ? 1.f : 0.f, sx, sy, radius, shimmer, bottomRight},
          {x, y + h, 0.f, 1.f, 0.f, effect ? 1.f : 0.f, sx, sy, radius, shimmer, bottomLeft},
      };
      PushQuad(state, corners);
    }

    inline ClipRect IntersectClip(const DrawState &state, int x, int y, int clipWidth, int clipHeight)
    {
      ClipRect next = {x, y, x + clipWidth, y + clipHeight};

      if (state.clipDepth > 0)
      {
        const ClipRect &previous = state.clipStack[state.clipDepth - 1];
        next.left = std::max(next.left, previous.left);
        next.top = std::max(next.top, previous.top);
        next.right = std::min(next.right, previous.right);
        next.bottom = std::min(next.bottom, previous.bottom);
      }

      next.left = std::max(0, std::min(next.left, static_cast<int>(state.width)));
      next.top = std::max(0, std::min(next.top, static_cast<int>(state.height)));
      next.right = std::max(next.left, std::min(next.right, static_cast<int>(state.width)));
      next.bottom = std::max(next.top, std::min(next.bottom, static_cast<int>(state.height)));
      return next;
    }

  } // namespace UiCpu
} // namespace FGUI

#endif // FGUI_UI_CPU_HH