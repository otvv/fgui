//
// Demo render loop (external overlay on the desktop).
//

#ifndef FGUI_EXAMPLES_DEMO_RENDER_HOST_HH
#define FGUI_EXAMPLES_DEMO_RENDER_HOST_HH

#include <functional>

namespace FguiDemo
{
  bool InitRenderer(int width, int height, const char *title);
  bool PumpMessages();
  void Frame(const std::function<void()> &drawUi);
  void ShutdownRenderer();
} // namespace FguiDemo

#endif // FGUI_EXAMPLES_DEMO_RENDER_HOST_HH