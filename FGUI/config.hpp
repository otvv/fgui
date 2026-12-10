//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_CONFIG_HH
#define FGUI_CONFIG_HH

#include "internal/definitions.hpp"

namespace FGUI
{
  // Color scheme. Change these values to restyle the menu. Widgets read them as-is.
  class CConfig
  {
  public:
    COLOR m_clrAccent = {106, 160, 246, 255};
    COLOR m_clrBackground = {25, 25, 25, 255};
    COLOR m_clrWindow = {35, 35, 35, 255};
    COLOR m_clrGroup = {42, 42, 42, 255};
    COLOR m_clrSurface = {48, 48, 48, 255};
    COLOR m_clrField = {28, 28, 28, 255};
    COLOR m_clrButton = {52, 52, 52, 255};
    COLOR m_clrButtonHovered = {64, 64, 64, 255};
    COLOR m_clrBorder = {70, 70, 70, 255};
    COLOR m_clrHairline = {55, 55, 55, 255};
    COLOR m_clrText = {230, 230, 230, 255};
    COLOR m_clrTextMuted = {160, 160, 160, 255};
    COLOR m_clrTrack = {30, 30, 30, 255};
    COLOR m_clrOverlay = {0, 0, 0, 160};
  };

  inline CConfig CONFIG;

} // namespace FGUI

#endif // FGUI_CONFIG_HH
