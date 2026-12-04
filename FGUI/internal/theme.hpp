//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_THEME_HH
#define FGUI_THEME_HH

#include <algorithm>

#include "definitions.hpp"
#include "../renderer/d3d12.hpp"

namespace FGUI
{
  class CStyle
  {
  public:
    void SetAccent(COLOR color)
    {
      m_accent = color;
    }

    COLOR Accent() const
    {
      return m_accent;
    }

    COLOR AccentBright() const
    {
      return COLOR::HSBToRGB(COLOR::GetHue(m_accent), 0.38f, 1.f, m_accent.m_ucAlpha);
    }

    COLOR AccentDeep() const
    {
      return COLOR::HSBToRGB(COLOR::GetHue(m_accent), 0.72f, 0.62f, m_accent.m_ucAlpha);
    }

    // Same hue as the accent, held down so the window stays a dark shade of it.
    COLOR Shade(float saturation, float brightness) const
    {
      return COLOR::HSBToRGB(COLOR::GetHue(m_accent), saturation, brightness);
    }

    COLOR Background() const { return Shade(0.42f, 0.05f); }
    COLOR WindowTop() const { return Shade(0.16f, 0.14f); }
    COLOR WindowSurface() const { return Shade(0.34f, 0.09f); }
    COLOR WindowEdge() const { return Shade(0.20f, 0.18f); }
    COLOR Surface() const { return Shade(0.30f, 0.11f); }
    COLOR SurfaceRaised() const { return Shade(0.24f, 0.15f); }
    COLOR Field() const { return Shade(0.36f, 0.08f); }
    COLOR Border() const { return {96, 92, 108, 255}; }
    COLOR Hairline() const { return {52, 48, 64, 255}; }
    COLOR Text() const { return {244, 240, 255, 255}; }
    COLOR TextMuted() const { return {176, 164, 204, 255}; }

    // Same softness as the muted text, on the accent hue. Default accent is the theme blue.
    COLOR SoftAccent() const
    {
      return COLOR::HSBToRGB(COLOR::GetHue(m_accent), 0.42f, 0.88f);
    }
    COLOR Track() const { return Shade(0.28f, 0.12f); }
    COLOR Shadow() const { return {0, 0, 0, 70}; }

    // TODO: move this to the renderer
    void DropShadow(int x, int y, int width, int height, int radius, int depth = 8) const
    {
      RENDER.RoundedRectangle(x + 1, y + depth, width, height, radius, {0, 0, 0, 32});
      RENDER.RoundedRectangle(x, y + depth / 2, width, height, radius, {0, 0, 0, 58});
    }

    void Panel(int x, int y, int width, int height, int radius = 12, bool shimmer = false, bool quiet = false) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      DropShadow(x, y, width, height, radius, 10);

      if (quiet)
      {
        COLOR tint = WindowSurface();
        tint.m_ucAlpha = 128;
        RENDER.BlurredRectangle(x, y, width, height, radius, tint);

        const int iBorder = 1;
        const auto edge = [&](int clipX, int clipY, int clipW, int clipH) {
          RENDER.PushClip(clipX, clipY, clipW, clipH);
          RENDER.RoundedRectangle(x, y, width, height, radius, WindowEdge());
          RENDER.PopClip();
        };
        edge(x, y, width, iBorder);
        edge(x, y + height - iBorder, width, iBorder);
        edge(x, y, iBorder, height);
        edge(x + width - iBorder, y, iBorder, height);
        return;
      }

      RENDER.RoundedRectangle(x, y, width, height, radius, Border());

      RENDER.RoundedRectangle(x + 1, y + 1, width - 2, height - 2, radius - 1, Surface(), shimmer, true);
    }

    void FieldBox(int x, int y, int width, int height, bool hot) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      DropShadow(x, y, width, height, 6, 5);
      RENDER.RoundedRectangle(x, y, width, height, 6, hot ? Accent() : Border());
      RENDER.RoundedRectangle(x + 1, y + 1, width - 2, height - 2, 5, Field(), false, true);
    }

    void Button(int x, int y, int width, int height, bool hot, bool filled = false) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      DropShadow(x, y, width, height, 6, 5);

      if (hot || filled)
      {
        RENDER.RoundedGradient(x, y, width, height, 6, AccentBright(), AccentDeep(), false, hot, true);
        return;
      }

      RENDER.RoundedRectangle(x, y, width, height, 6, Border());
      RENDER.RoundedRectangle(x + 1, y + 1, width - 2, height - 2, 5, SurfaceRaised(), false, true);
    }

    // Black fade with a chevron. towardEnd points at the content still out of view.
    // horizontal false is a vertical list. amount is 0..1 and fades the cue out at the end.
    // corners < 0 follows the edge: top, bottom, left, or right. Pass a radius so the fade matches the panel.
    void ScrollCue(int x, int y, int width, int height, bool towardEnd, bool horizontal, float amount, int radius = 8, int corners = -1) const
    {
      if (width <= 2 || height <= 2 || amount <= 0.01f)
      {
        return;
      }

      const int iAlpha = static_cast<int>(170.f * std::min(amount, 1.f));
      const COLOR clrSolid = {0, 0, 0, static_cast<std::uint8_t>(iAlpha)};
      const COLOR clrClear = {0, 0, 0, 0};
      const int iCorners = corners >= 0 ? corners : !horizontal ? (towardEnd ? 2 : 1) : (towardEnd ? 7 : 6);

      RENDER.RoundedGradient(x, y, width, height, radius, towardEnd ? clrClear : clrSolid, towardEnd ? clrSolid : clrClear, horizontal, false, false, iCorners);

      COLOR clrArrow = SoftAccent();
      clrArrow.m_ucAlpha = static_cast<std::uint8_t>(220.f * std::min(amount, 1.f));
      const int iCx = x + width / 2;
      const int iCy = y + height / 2;

      if (!horizontal && towardEnd)
      {
        RENDER.Rectangle(iCx - 5, iCy - 1, 10, 2, clrArrow);
        RENDER.Rectangle(iCx - 3, iCy + 1, 6, 2, clrArrow);
        RENDER.Rectangle(iCx - 1, iCy + 3, 2, 2, clrArrow);
      }
      else if (!horizontal)
      {
        RENDER.Rectangle(iCx - 1, iCy - 3, 2, 2, clrArrow);
        RENDER.Rectangle(iCx - 3, iCy - 1, 6, 2, clrArrow);
        RENDER.Rectangle(iCx - 5, iCy + 1, 10, 2, clrArrow);
      }
      else if (towardEnd)
      {
        RENDER.Rectangle(iCx - 1, iCy - 5, 2, 10, clrArrow);
        RENDER.Rectangle(iCx + 1, iCy - 3, 2, 6, clrArrow);
        RENDER.Rectangle(iCx + 3, iCy - 1, 2, 2, clrArrow);
      }
      else
      {
        RENDER.Rectangle(iCx - 3, iCy - 1, 2, 2, clrArrow);
        RENDER.Rectangle(iCx - 1, iCy - 3, 2, 6, clrArrow);
        RENDER.Rectangle(iCx + 1, iCy - 5, 2, 10, clrArrow);
      }
    }

    // edge: 0 middle (square), 1 first row (round the top), 2 last row (round the bottom), 3 a single row.
    // 4 top-left, 5 bottom-left, 6 both left corners. The right side stays square beside a scrollbar.
    void Selection(int x, int y, int width, int height, bool hot, int edge = 0) const
    {
      if (width <= 0 || height <= 0)
      {
        return;
      }

      const int corners = edge == 1 ? 1 : edge == 2 ? 2 : edge == 4 ? 4 : edge == 5 ? 5 : edge == 6 ? 6 : 0;
      const int radius = edge == 0 ? 0 : 8;
      RENDER.RoundedRectangle(x, y, width, height, radius, Accent(), hot, radius > 0, corners);
    }

    void Tooltip(int x, int y, int width, int height) const
    {
      Panel(x, y, width, height, 8, false);
    }

    // Frosted group. The tint alpha is how much of the solid color covers the blur.
    void GroupBox(int x, int y, int width, int height) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      DropShadow(x, y, width, height, 10, 10);

      COLOR tint = Surface();
      tint.m_ucAlpha = 112;
      RENDER.BlurredRectangle(x, y, width, height, 10, tint);

      const int iBorder = 1;
      const auto edge = [&](int clipX, int clipY, int clipW, int clipH) {
        RENDER.PushClip(clipX, clipY, clipW, clipH);
        RENDER.RoundedRectangle(x, y, width, height, 10, WindowEdge());
        RENDER.PopClip();
      };
      edge(x, y, width, iBorder);
      edge(x, y + height - iBorder, width, iBorder);
      edge(x, y, iBorder, height);
      edge(x + width - iBorder, y, iBorder, height);
    }

  private:
    COLOR m_accent{106, 160, 246, 255};
  };

  inline CStyle STYLE;

} // namespace FGUI

#endif // FGUI_THEME_HH
