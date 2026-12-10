//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_THEME_HH
#define FGUI_THEME_HH

#include <algorithm>

#include "helpers.hpp"
#include "../config.hpp"
#include "../renderer/d3d12.hpp"

namespace FGUI
{
  class CStyle
  {
  public:
    void SetAccent(COLOR color)
    {
      CONFIG.m_clrAccent = color;
    }

    COLOR Accent() const { return CONFIG.m_clrAccent; }
    COLOR Background() const { return CONFIG.m_clrBackground; }
    COLOR Surface() const { return CONFIG.m_clrSurface; }
    COLOR SurfaceRaised() const { return CONFIG.m_clrButtonHovered; }
    COLOR Field() const { return CONFIG.m_clrField; }
    COLOR Border() const { return CONFIG.m_clrBorder; }
    COLOR Hairline() const { return CONFIG.m_clrHairline; }
    COLOR Text() const { return CONFIG.m_clrText; }
    COLOR TextMuted() const { return CONFIG.m_clrTextMuted; }
    COLOR SoftAccent() const { return CONFIG.m_clrTextMuted; }
    COLOR Track() const { return CONFIG.m_clrTrack; }

    void DropShadow(int x, int y, int width, int height, int radius, int depth = 8) const
    {
      IGNORE_ARGS(x, y, width, height, radius, depth);
    }

    void Outline(int x, int y, int width, int height, COLOR color) const
    {
      if (width <= 0 || height <= 0)
      {
        return;
      }

      RENDER.Rectangle(x, y, width, 1, color);
      RENDER.Rectangle(x, y + height - 1, width, 1, color);
      RENDER.Rectangle(x, y, 1, height, color);
      RENDER.Rectangle(x + width - 1, y, 1, height, color);
    }

    void Panel(int x, int y, int width, int height, int radius = 12, bool shimmer = false, bool quiet = false) const
    {
      IGNORE_ARGS(radius, shimmer, quiet);

      if (width <= 2 || height <= 2)
      {
        return;
      }

      RENDER.Rectangle(x, y, width, height, quiet ? CONFIG.m_clrWindow : CONFIG.m_clrSurface);
      Outline(x, y, width, height, CONFIG.m_clrBorder);
    }

    void FieldBox(int x, int y, int width, int height, bool hot) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      RENDER.Rectangle(x, y, width, height, CONFIG.m_clrField);
      Outline(x, y, width, height, hot ? CONFIG.m_clrAccent : CONFIG.m_clrBorder);
    }

    void Button(int x, int y, int width, int height, bool hot, bool filled = false) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      COLOR clrFill = CONFIG.m_clrButton;

      if (filled)
      {
        clrFill = CONFIG.m_clrAccent;
      }
      else if (hot)
      {
        clrFill = CONFIG.m_clrButtonHovered;
      }

      RENDER.Rectangle(x, y, width, height, clrFill);
      Outline(x, y, width, height, CONFIG.m_clrBorder);
    }

    void ScrollCue(int x, int y, int width, int height, bool towardEnd, bool horizontal, float amount, int radius = 8, int corners = -1) const
    {
      IGNORE_ARGS(radius, corners);

      if (width <= 2 || height <= 2 || amount <= 0.01f)
      {
        return;
      }

      COLOR clrSolid = CONFIG.m_clrOverlay;
      clrSolid.m_ucAlpha = static_cast<std::uint8_t>(clrSolid.m_ucAlpha * std::min(amount, 1.f));
      const COLOR clrClear = {clrSolid.m_ucRed, clrSolid.m_ucGreen, clrSolid.m_ucBlue, 0};
      RENDER.Gradient(x, y, width, height, towardEnd ? clrClear : clrSolid, towardEnd ? clrSolid : clrClear, horizontal);

      COLOR clrArrow = CONFIG.m_clrTextMuted;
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

    void Selection(int x, int y, int width, int height, bool hot, int edge = 0) const
    {
      IGNORE_ARGS(hot, edge);

      if (width <= 0 || height <= 0)
      {
        return;
      }

      RENDER.Rectangle(x, y, width, height, CONFIG.m_clrAccent);
    }

    void Tooltip(int x, int y, int width, int height) const
    {
      Panel(x, y, width, height);
    }

    void GroupBox(int x, int y, int width, int height) const
    {
      if (width <= 2 || height <= 2)
      {
        return;
      }

      RENDER.Rectangle(x, y, width, height, CONFIG.m_clrGroup);
      Outline(x, y, width, height, CONFIG.m_clrBorder);
    }
  };

  inline CStyle STYLE;

} // namespace FGUI

#endif // FGUI_THEME_HH
