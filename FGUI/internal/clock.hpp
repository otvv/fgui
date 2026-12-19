//
// FGUI - monotonic clock used by animation and input repeat
//

#ifndef FGUI_CLOCK_HH
#define FGUI_CLOCK_HH

#include <chrono>
#include <cstdint>

namespace FGUI
{
  inline std::uint64_t NowMs()
  {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
  }
} // namespace FGUI

#endif // FGUI_CLOCK_HH
