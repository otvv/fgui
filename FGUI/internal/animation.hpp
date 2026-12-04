//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_ANIMATION_HH
#define FGUI_ANIMATION_HH

#include <algorithm>
#include <cmath>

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
  // Motion styles a widget can run. Combine them with | . NONE turns motion off.
  using ANIMATION = enum struct ESAnimation_t : int {
    NONE = 0,
    FADE = 1 << 0,
    SCROLL = 1 << 1,
    SLIDE = 1 << 2
  };

  inline ANIMATION operator|(ANIMATION left, ANIMATION right)
  {
    return static_cast<ANIMATION>(static_cast<int>(left) | static_cast<int>(right));
  }

  // Shared animation timing. The type itself is chosen on each widget.
  class CAnimation
  {
  public:
    void SetSpeed(int milliseconds)
    {
      m_iSpeed = std::max(1, milliseconds);
    }

    int GetSpeed() const
    {
      return m_iSpeed;
    }

    // When off, scroll and slide jump to the target instead of easing.
    void SetEase(bool enabled)
    {
      m_bEase = enabled;
    }

    bool GetEase() const
    {
      return m_bEase;
    }

  private:
    int m_iSpeed = 180;
    bool m_bEase = true;
  };

  inline CAnimation ANIM;

  // Slides a 0..1 value toward a target. Used by the arrow gradient.
  class CFade
  {
  public:
    float Toward(float target, bool play)
    {
      target = std::clamp(target, 0.f, 1.f);

      if (!play)
      {
        m_flValue = target;
        return m_flValue;
      }

      const unsigned long long ullNow = ::GetTickCount64();
      float flDelta = m_ullTick == 0 ? 16.f : static_cast<float>(ullNow - m_ullTick);
      m_ullTick = ullNow;

      if (flDelta > 48.f)
      {
        flDelta = 48.f;
      }

      const float flBlend = 1.f - std::exp(-flDelta / static_cast<float>(ANIM.GetSpeed()));
      m_flValue += (target - m_flValue) * flBlend;

      if (std::fabs(m_flValue - target) < 0.004f)
      {
        m_flValue = target;
      }

      return m_flValue;
    }

    float Value() const
    {
      return m_flValue;
    }

  private:
    float m_flValue = 0.f;
    unsigned long long m_ullTick = 0;
  };

} // namespace FGUI

#endif // FGUI_ANIMATION_HH
