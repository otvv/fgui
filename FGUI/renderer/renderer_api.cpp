//
// FGUI - shared CRenderer draw forwards
//

#include "renderer.hpp"
#include "ui_draw.hpp"

namespace FGUI
{
  void CRenderer::PushClip(int x, int y, int width, int height)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::PushClip(*gpu, x, y, width, height);
    }
  }

  void CRenderer::PopClip()
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::PopClip(*gpu);
    }
  }

  void CRenderer::CreateFont(FONT &font, const std::string &family, int size, bool bold, int flags)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::CreateFont(*gpu, font, family, size, bold, flags);
    }
  }

  DIMENSION CRenderer::GetTextSize(FONT font, const std::string &text)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      return UiDraw::GetTextSize(*gpu, font, text);
    }

    return {0, 0};
  }

  void CRenderer::Rectangle(int x, int y, int width, int height, COLOR color)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::Rectangle(*gpu, x, y, width, height, color);
    }
  }

  void CRenderer::Outline(int x, int y, int width, int height, COLOR color)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::Outline(*gpu, x, y, width, height, color);
    }
  }

  void CRenderer::Gradient(int x, int y, int width, int height, COLOR first, COLOR second, bool horizontal)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::Gradient(*gpu, x, y, width, height, first, second, horizontal);
    }
  }

  void CRenderer::RoundedRectangle(int x, int y, int width, int height, int radius, COLOR color, bool glass, int corners)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::RoundedRectangle(*gpu, x, y, width, height, radius, color, glass, corners);
    }
  }

  void CRenderer::RoundedGradient(int x, int y, int width, int height, int radius, COLOR first, COLOR second, bool horizontal, bool glass, int corners)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::RoundedGradient(*gpu, x, y, width, height, radius, first, second, horizontal, glass, corners);
    }
  }

  void CRenderer::Line(int x1, int y1, int x2, int y2, COLOR color)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::Line(*gpu, x1, y1, x2, y2, color);
    }
  }

  void CRenderer::Text(int x, int y, FONT font, COLOR color, const std::string &text)
  {
    if (UiDraw::Gpu *gpu = DrawGpu())
    {
      UiDraw::Text(*gpu, x, y, font, color, text);
    }
  }
} // namespace FGUI
