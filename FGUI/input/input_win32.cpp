//
// FGUI - Win32 poller. Replace this file when porting to another OS.
//

#include "input.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace FGUI
{
  void PlatformPoll(CInput &input)
  {
    for (unsigned int key = 0; key < FGUI_KEY_COUNT; ++key)
    {
      input.SetKey(key, (::GetAsyncKeyState(static_cast<int>(key)) & 0x8000) != 0);
    }

    ::POINT cursor = {0, 0};
    if (!::GetCursorPos(&cursor))
    {
      return;
    }

    if (HWND surface = static_cast<HWND>(input.Surface()))
    {
      ::ScreenToClient(surface, &cursor);
    }

    input.SetCursor(cursor.x, cursor.y);
  }
} // namespace FGUI