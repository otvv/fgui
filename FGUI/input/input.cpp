//
// FGUI - feature rich graphical user interface
//

#include "input.hpp"

#include <algorithm>
#include <iterator>

namespace FGUI
{
  void CInput::Attach(HWND window)
  {
    m_window = window;
    m_seeded = false;
  }

  void CInput::PullInput()
  {
    bool held[256] = {};

    for (int key = 0; key < 256; ++key)
    {
      held[key] = (GetAsyncKeyState(key) & 0x8000) != 0;
    }

    ::POINT cursor = {0, 0};
    if (::GetCursorPos(&cursor) && m_window)
    {
      ::ScreenToClient(m_window, &cursor);
    }

    // The first sample has no previous frame, so it must not report every
    // key that is already down as a fresh press.
    if (!m_seeded)
    {
      std::copy(std::begin(held), std::end(held), std::begin(m_held));
      std::copy(std::begin(held), std::end(held), std::begin(m_previous));
      m_cursor = {cursor.x, cursor.y};
      m_previousCursor = m_cursor;
      m_seeded = true;
      return;
    }

    std::copy(std::begin(m_held), std::end(m_held), std::begin(m_previous));
    std::copy(std::begin(held), std::end(held), std::begin(m_held));
    m_previousCursor = m_cursor;
    m_cursor = {cursor.x, cursor.y};

    m_wheelNotches = m_wheelAccumulator / WHEEL_DELTA;
    m_wheelAccumulator -= m_wheelNotches * WHEEL_DELTA;
  }

  bool CInput::IsKeyHeld(unsigned int key) const
  {
    return key < 256 && m_held[key];
  }

  bool CInput::IsKeyPressed(unsigned int key) const
  {
    return key < 256 && m_held[key] && !m_previous[key];
  }

  bool CInput::IsKeyReleased(unsigned int key) const
  {
    return key < 256 && !m_held[key] && m_previous[key];
  }

  POINT CInput::GetCursorPos() const
  {
    return m_cursor;
  }

  POINT CInput::GetCursorPosDelta() const
  {
    return {m_cursor.m_iX - m_previousCursor.m_iX, m_cursor.m_iY - m_previousCursor.m_iY};
  }

  void CInput::AddWheel(int delta)
  {
    m_wheelAccumulator += delta;
  }

  int CInput::GetWheelDelta() const
  {
    return m_wheelNotches;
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

    // Widget areas store width in m_iRight and height in m_iBottom.
    const int right = area.m_iLeft + area.m_iRight;
    const int bottom = area.m_iTop + area.m_iBottom;

    return m_cursor.m_iX >= area.m_iLeft && m_cursor.m_iY >= area.m_iTop && m_cursor.m_iX < right && m_cursor.m_iY < bottom;
  }

} // namespace FGUI
