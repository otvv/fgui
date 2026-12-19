//
// FGUI - shared immediate-mode draw API (D3D12 + Vulkan)
//

#ifndef FGUI_UI_DRAW_HH
#define FGUI_UI_DRAW_HH

#include "ui_cpu.hpp"
#include "../internal/definitions.hpp"

#include <functional>
#include <string>

namespace FGUI
{
  namespace UiDraw
  {
    struct Gpu
    {
      UiCpu::DrawState state;
      std::function<void()> uploadDirty;
      std::function<void()> flush;
      std::function<void(int srv)> useSrv;
      std::function<bool(int pageIndex)> createAtlasPage;
      std::function<void(const UiCpu::ClipRect &)> pushClipScissor;
      std::function<void()> popClipScissor;
    };

    void CreateFont(Gpu &gpu, FONT &font, const std::string &family, int size, bool bold, int flags);
    DIMENSION GetTextSize(Gpu &gpu, FONT font, const std::string &text);
    void Rectangle(Gpu &gpu, int x, int y, int width, int height, COLOR color);
    void Outline(Gpu &gpu, int x, int y, int width, int height, COLOR color);
    void Gradient(Gpu &gpu, int x, int y, int width, int height, COLOR first, COLOR second, bool horizontal);
    void RoundedRectangle(Gpu &gpu, int x, int y, int width, int height, int radius, COLOR color, bool glass, int corners);
    void RoundedGradient(Gpu &gpu, int x, int y, int width, int height, int radius, COLOR first, COLOR second, bool horizontal, bool glass, int corners);
    void Line(Gpu &gpu, int x1, int y1, int x2, int y2, COLOR color);
    void Text(Gpu &gpu, int x, int y, FONT font, COLOR color, const std::string &text);

    void PushClip(Gpu &gpu, int x, int y, int width, int height);
    void PopClip(Gpu &gpu);

    inline bool EnsureAtlasPage(Gpu &gpu, int pageIndex)
    {
      if (pageIndex < 0 || pageIndex >= static_cast<int>(gpu.state.pages.size()))
      {
        return false;
      }

      if (gpu.state.pages[pageIndex].gpuReady)
      {
        return true;
      }

      if (!gpu.createAtlasPage)
      {
        return false;
      }

      gpu.state.pages[pageIndex].gpuReady = gpu.createAtlasPage(pageIndex);
      return gpu.state.pages[pageIndex].gpuReady;
    }

  } // namespace UiDraw
} // namespace FGUI

#endif // FGUI_UI_DRAW_HH
