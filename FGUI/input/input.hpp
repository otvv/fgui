//
// FGUI - keyboard and mouse input
//

#ifndef FGUI_INPUT_HH
#define FGUI_INPUT_HH

#include "input_config.hpp"
#include "keys.hpp"
#include "../internal/definitions.hpp"

namespace FGUI
{
  class CInput
  {
  public:
    // Native window used only to convert screen cursor coordinates into UI space.
    void SetSurface(void *nativeWindow);
    void *Surface() const;

    // Host can feed state directly. PullInput also polls the current platform.
    void SetCursor(int x, int y);
    void SetKey(unsigned int key, bool held);
    void AddWheel(int delta);

    // Default is on. Turn this off when the host feeds SetCursor/SetKey itself.
    void SetPlatformPoll(bool enabled);
    bool PlatformPollEnabled() const;

    void PullInput();

    bool IsKeyHeld(unsigned int key) const;
    bool IsKeyHeld(KEY key) const { return IsKeyHeld(KeyIndex(key)); }

    bool IsKeyPressed(unsigned int key) const;
    bool IsKeyPressed(KEY key) const { return IsKeyPressed(KeyIndex(key)); }

    bool IsKeyReleased(unsigned int key) const;
    bool IsKeyReleased(KEY key) const { return IsKeyReleased(KeyIndex(key)); }

    POINT GetCursorPos() const;
    POINT GetCursorPosDelta() const;
    bool IsCursorInArea(AREA area) const;

    int ConsumeWheel();

  private:
    void *m_surface = nullptr;
    bool m_seeded = false;
    bool m_platformPoll = true;
    bool m_held[FGUI_KEY_COUNT] = {};
    bool m_previous[FGUI_KEY_COUNT] = {};
    POINT m_cursor = {0, 0};
    POINT m_previousCursor = {0, 0};
    int m_wheelAccumulator = 0;
    int m_wheelNotches = 0;
  };

  inline CInput INPUT;

} // namespace FGUI

#endif // FGUI_INPUT_HH