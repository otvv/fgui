//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_INPUT_HH
#define FGUI_INPUT_HH

#include "../internal/definitions.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace FGUI
{
  // Win32 keyboard and mouse. PullInput() samples once per frame so pressed
  // and released are edges, and the cursor delta is the movement since the
  // previous sample. Key codes are virtual-key codes.
  class CInput
  {
  public:
    void Attach(HWND window);

    void PullInput();

    bool IsKeyHeld(unsigned int key) const;
    bool IsKeyPressed(unsigned int key) const;
    bool IsKeyReleased(unsigned int key) const;

    POINT GetCursorPos() const;
    POINT GetCursorPosDelta() const;
    bool IsCursorInArea(AREA area) const;

    // Positive is a wheel click away from the user (scroll up).
    void AddWheel(int delta);
    int GetWheelDelta() const;
    int ConsumeWheel();

  private:
    HWND m_window = nullptr;
    bool m_seeded = false;
    bool m_held[256] = {};
    bool m_previous[256] = {};
    POINT m_cursor = {0, 0};
    POINT m_previousCursor = {0, 0};
    int m_wheelAccumulator = 0;
    int m_wheelNotches = 0;
  };

  inline CInput INPUT;

} // namespace FGUI

#endif // FGUI_INPUT_HH
