//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_SCROLL_HH
#define FGUI_SCROLL_HH

#include <algorithm>
#include <cmath>

#include "animation.hpp"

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
  // Slides the visible offset toward a target. The curve eases in, then settles.
  class CEaseScroll
  {
  public:
    void SetTarget(float target, float maxOffset)
    {
      target = std::clamp(target, 0.f, std::max(0.f, maxOffset));

      if (std::fabs(target - m_flTarget) < 0.5f)
      {
        return;
      }

      m_flFrom = m_flOffset;
      m_flTarget = target;

      if (std::fabs(m_flTarget - m_flOffset) < 0.5f)
      {
        m_flOffset = m_flTarget;
        m_bAnimating = false;
        return;
      }

      m_ullStart = ::GetTickCount64();
      m_bAnimating = true;
    }

    void Nudge(float delta, float maxOffset)
    {
      SetTarget(m_flTarget + delta, maxOffset);
    }

    void Snap(float target, float maxOffset)
    {
      m_flTarget = std::clamp(target, 0.f, std::max(0.f, maxOffset));
      m_flOffset = m_flTarget;
      m_bAnimating = false;
    }

    // Keeps chasing a moving target, so a dragged thumb eases instead of jumping.
    void Follow(float target, float maxOffset, bool play)
    {
      target = std::clamp(target, 0.f, std::max(0.f, maxOffset));
      m_flTarget = target;

      if (!play || !ANIM.GetEase())
      {
        m_flOffset = m_flTarget;
        m_bAnimating = false;
        return;
      }

      const unsigned long long ullNow = ::GetTickCount64();
      float flDelta = m_ullFollow == 0 ? 16.f : static_cast<float>(ullNow - m_ullFollow);
      m_ullFollow = ullNow;

      if (flDelta > 48.f)
      {
        flDelta = 48.f;
      }

      const float flTau = std::max(1.f, static_cast<float>(ANIM.GetSpeed()) * (80.f / 180.f));
      const float flBlend = 1.f - std::exp(-flDelta / flTau);
      m_flOffset += (target - m_flOffset) * flBlend;

      if (std::fabs(m_flOffset - target) < 0.5f)
      {
        m_flOffset = target;
      }

      m_bAnimating = false;
    }

    // Starts the settle animation even when the target value did not change.
    void Retarget(float target, float maxOffset)
    {
      target = std::clamp(target, 0.f, std::max(0.f, maxOffset));
      m_flFrom = m_flOffset;
      m_flTarget = target;

      if (std::fabs(m_flTarget - m_flOffset) < 0.5f)
      {
        m_flOffset = m_flTarget;
        m_bAnimating = false;
        return;
      }

      m_ullStart = ::GetTickCount64();
      m_bAnimating = true;
    }

    void Update(bool play)
    {
      if (!play || !ANIM.GetEase())
      {
        m_flOffset = m_flTarget;
        m_bAnimating = false;
        return;
      }

      if (!m_bAnimating)
      {
        return;
      }

      const float flElapsed = static_cast<float>(::GetTickCount64() - m_ullStart);
      float flProgress = flElapsed / static_cast<float>(ANIM.GetSpeed());

      if (flProgress >= 1.f)
      {
        m_flOffset = m_flTarget;
        m_bAnimating = false;
        return;
      }

      flProgress = flProgress * flProgress * (3.f - 2.f * flProgress);
      m_flOffset = m_flFrom + (m_flTarget - m_flFrom) * flProgress;
    }

    float Offset() const
    {
      return m_flOffset;
    }

    float Target() const
    {
      return m_flTarget;
    }

  private:
    float m_flOffset = 0.f;
    float m_flTarget = 0.f;
    float m_flFrom = 0.f;
    unsigned long long m_ullStart = 0;
    unsigned long long m_ullFollow = 0;
    bool m_bAnimating = false;
  };

  // One step on the press, then faster steps while the arrow stays held.
  class CHoldRepeat
  {
  public:
    int Steps(bool pressed, bool held)
    {
      const unsigned long long ullNow = ::GetTickCount64();

      if (pressed)
      {
        m_ullNext = ullNow + 320;
        return 1;
      }

      if (held && ullNow >= m_ullNext)
      {
        m_ullNext = ullNow + 42;
        return 1;
      }

      return 0;
    }

  private:
    unsigned long long m_ullNext = 0;
  };

} // namespace FGUI

#endif // FGUI_SCROLL_HH
