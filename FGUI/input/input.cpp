//
// FGUI - portable input state
//

#include "input.hpp"

namespace FGUI
{
  void PlatformPoll(CInput &input);

  void CInput::SetSurface(void *nativeWindow)
  {
    m_surface = nativeWindow;
    m_seeded = false;
  }

  void *CInput::Surface() const
  {
    return m_surface;
  }

  void CInput::SetCursor(int x, int y)
  {
    m_cursor = {x, y};
  }

  void CInput::SetKey(unsigned int key, bool held)
  {
    if (key < FGUI_KEY_COUNT)
    {
      m_held[key] = held;
    }
  }

  void CInput::AddWheel(int delta)
  {
    m_wheelAccumulator += delta;
  }

  void CInput::SetPlatformPoll(bool enabled)
  {
    m_platformPoll = enabled;
  }

  bool CInput::PlatformPollEnabled() const
  {
    return m_platformPoll;
  }

  void CInput::PullInput()
  {
    if (m_seeded)
    {
      for (unsigned int key = 0; key < FGUI_KEY_COUNT; ++key)
      {
        m_previous[key] = m_held[key];
      }
      m_previousCursor = m_cursor;
    }

    if (m_platformPoll)
    {
      PlatformPoll(*this);
    }

    if (!m_seeded)
    {
      for (unsigned int key = 0; key < FGUI_KEY_COUNT; ++key)
      {
        m_previous[key] = m_held[key];
      }
      m_previousCursor = m_cursor;
      m_seeded = true;
      return;
    }

    m_wheelNotches = m_wheelAccumulator / FGUI_WHEEL_DELTA;
    m_wheelAccumulator -= m_wheelNotches * FGUI_WHEEL_DELTA;
  }

  bool CInput::IsKeyHeld(unsigned int key) const
  {
    return key < FGUI_KEY_COUNT && m_held[key];
  }

  bool CInput::IsKeyPressed(unsigned int key) const
  {
    return key < FGUI_KEY_COUNT && m_held[key] && !m_previous[key];
  }

  bool CInput::IsKeyReleased(unsigned int key) const
  {
    return key < FGUI_KEY_COUNT && !m_held[key] && m_previous[key];
  }

  POINT CInput::GetCursorPos() const
  {
    return m_cursor;
  }

  POINT CInput::GetCursorPosDelta() const
  {
    return {m_cursor.m_iX - m_previousCursor.m_iX, m_cursor.m_iY - m_previousCursor.m_iY};
  }

  int CInput::ConsumeWheel()
  {
    const int notches = m_wheelNotches;
    m_wheelNotches = 0;
    return notches;
  }

  bool CInput::IsCursorInArea(AREA area) const
  {
    if (area.m_iRight <= 0 || area.m_iBottom <= 0)
    {
      return false;
    }

    const int right = area.m_iLeft + area.m_iRight;
    const int bottom = area.m_iTop + area.m_iBottom;
    return m_cursor.m_iX >= area.m_iLeft && m_cursor.m_iY >= area.m_iTop && m_cursor.m_iX < right && m_cursor.m_iY < bottom;
  }

} // namespace FGUI