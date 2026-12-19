//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_DEFINITIONS_HH
#define FGUI_DEFINITIONS_HH

// includes
#include <cmath>
#include <string>
#include <stdint.h>
#include <algorithm>

namespace FGUI
{
  using POINT = struct SPoint_t
  {
    int m_iX, m_iY;
  };

  using DIMENSION = struct SDimension_t
  {
    int m_iWidth, m_iHeight;
  };

  using AREA = struct SArea_t
  {
    int m_iLeft, m_iTop, m_iRight, m_iBottom;
  };

  using RANGE = struct SRange_t
  {
    float m_flMin, m_flMax;
  };

  using COLOR = struct SColor_t
  {
    SColor_t() = default;

    SColor_t(std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha = 255) : m_ucRed(red), m_ucGreen(green), m_ucBlue(blue), m_ucAlpha(alpha) {}
    SColor_t(SColor_t color, std::uint8_t alpha) : m_ucRed(color.m_ucRed), m_ucGreen(color.m_ucGreen), m_ucBlue(color.m_ucBlue), m_ucAlpha(alpha) {}

    static std::uint8_t Channel(float value)
    {
      value = std::clamp(value, 0.f, 255.f);
      return static_cast<std::uint8_t>(value + 0.5f);
    }

    static SColor_t Interpolate(SColor_t color1, SColor_t color2, float ttt)
    {
      ttt = std::clamp(ttt, 0.f, 1.f);
      float flRed = color1.m_ucRed * (1.f - ttt) + (color2.m_ucRed * ttt);
      float flGreen = color1.m_ucGreen * (1.f - ttt) + (color2.m_ucGreen * ttt);
      float flBlue = color1.m_ucBlue * (1.f - ttt) + (color2.m_ucBlue * ttt);
      float flAlpha = color1.m_ucAlpha * (1.f - ttt) + (color2.m_ucAlpha * ttt);

      return SColor_t(Channel(flRed), Channel(flGreen), Channel(flBlue), Channel(flAlpha));
    }

    static SColor_t HSBToRGB(float hue, float saturation, float brightness, std::uint8_t alpha = 255)
    {
      hue = std::clamp(hue, 0.f, 1.f);
      saturation = std::clamp(saturation, 0.f, 1.f);
      brightness = std::clamp(brightness, 0.f, 1.f);

      float flHue = (hue == 1.f) ? 0.f : (hue * 6.f);
      float flF = flHue - static_cast<int>(flHue);
      float flP = brightness * (1.f - saturation);
      float flQ = brightness * (1.f - saturation * flF);
      float flT = brightness * (1.f - (saturation * (1.f - flF)));

      switch (static_cast<int>(flHue))
      {
      case 0:
        return SColor_t(Channel(brightness * 255.f), Channel(flT * 255.f), Channel(flP * 255.f), alpha);
      case 1:
        return SColor_t(Channel(flQ * 255.f), Channel(brightness * 255.f), Channel(flP * 255.f), alpha);
      case 2:
        return SColor_t(Channel(flP * 255.f), Channel(brightness * 255.f), Channel(flT * 255.f), alpha);
      case 3:
        return SColor_t(Channel(flP * 255.f), Channel(flQ * 255.f), Channel(brightness * 255.f), alpha);
      case 4:
        return SColor_t(Channel(flT * 255.f), Channel(flP * 255.f), Channel(brightness * 255.f), alpha);
      default:
        return SColor_t(Channel(brightness * 255.f), Channel(flP * 255.f), Channel(flQ * 255.f), alpha);
      }
    }

    static float GetHue(SColor_t color)
    {
      float flRed = (color.m_ucRed / 255.f);
      float flGreen = (color.m_ucGreen / 255.f);
      float flBlue = (color.m_ucBlue / 255.f);

      float flMax = std::fmaxf(std::fmaxf(flRed, flGreen), flBlue);
      float flMin = std::fminf(std::fminf(flRed, flGreen), flBlue);

      float flDelta = (flMax - flMin);

      if (flDelta != 0.f)
      {
        float flHue = 0.f;

        if (flRed == flMax)
        {
          flHue = (flGreen - flBlue) / flDelta;
        }
        else
        {
          if (flGreen == flMax)
          {
            flHue = 2.f + (flBlue - flRed) / flDelta;
          }
          else
          {
            flHue = 4.f + (flRed - flGreen) / flDelta;
          }
        }

        flHue *= 60.f;

        if (flHue < 0.f)
        {
          flHue += 360.f;
        }

        return (flHue / 360.f);
      }
      else
      {
        return 0.f;
      }
    }

    std::uint8_t m_ucRed, m_ucGreen, m_ucBlue, m_ucAlpha;
  };

  // Font decoration (VGUI-style). Bold is a separate CreateFont argument. Combine flags with bitwise OR.
  using FONT_FLAG = enum struct ESFontFlag_t : int {
    NONE = 0,
    ITALIC = 1 << 0,
    UNDERLINE = 1 << 1,
    OUTLINE = 1 << 2,
  };

  using WIDGET_FONT = struct SWidgetFont_t
  {
    std::string m_strFamily;
    int m_iSize = 12;
    bool m_bBold = false;
    int m_nFlags = static_cast<int>(FONT_FLAG::NONE);
  };

  using WIDGET_TYPE = enum struct ESWidgetType_t : int {
    BUTTON = 0,
    CHECKBOX,
    COLORPICKER,
    COMBOBOX,
    CONTAINER,
    ITEMSELECTOR,
    KEYBINDER,
    LABEL,
    LISTBOX,
    MULTIBOX,
    SLIDER,
    TABPANEL,
    TEXTBOX
  };

  // How a widget is placed after the previous one. Vertical is the default.
  // Group boxes use horizontal, then wrap and resize when they run out of room.
  using LAYOUT_FLOW = enum struct ESLayoutFlow_t : int {
    VERTICAL = 0,
    HORIZONTAL
  };

  using WIDGET_FLAG = enum struct ESWidgetFlag_t : int {
    DRAW_FIRST = 0x1,
    DRAWABLE = 0x2,
    CLICKABLE = 0x4,
    SAVABLE = 0x8,
    FOCUSABLE = 0x10,

    FULLSCREEN = 0x20, // this is exclusively for window Containers
    LIMIT = 0x40 // this is exclusively for window Containers
  };

  using WIDGET_STATUS = enum struct ESWidgetState_t : int {
    NONE = 0,
    HOVERED

    // TODO: add more status flags
  };

  constexpr int kWindowHeader = 35;
  constexpr int kWindowTitleBar = 33;
  constexpr int kWindowClipTop = 34;

} // namespace FGUI

#endif // FGUI_DEFINITIONS_HH
