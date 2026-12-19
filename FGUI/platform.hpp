//
// FGUI - OS services used by widgets. Replace the matching .cpp when porting.
//

#ifndef FGUI_PLATFORM_HH
#define FGUI_PLATFORM_HH

#include <string>

namespace FGUI
{
  bool ClipboardSet(const std::string &utf8);
  std::string ClipboardGet();
  void OpenUrl(const std::string &url);
  std::string FontDirectory();
} // namespace FGUI

#endif // FGUI_PLATFORM_HH
