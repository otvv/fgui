//
// Demo overlay host for fgui_demo.
//

#include "demo_render_host.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "FGUI/input/input.hpp"
#include "FGUI/inject/inject.hpp"

namespace FguiDemo
{
  namespace
  {
    bool g_ready = false;
  }

  bool InitRenderer(int, int, const char *)
  {
    if (g_ready)
    {
      return true;
    }

    if (!FGUI::Inject::External::Initialize(::GetDesktopWindow()))
    {
      return false;
    }

    FGUI::INPUT.SetSurface(FGUI::Inject::External::OverlayWindow());
    g_ready = true;
    return true;
  }

  bool PumpMessages()
  {
    if (!g_ready)
    {
      return false;
    }

    MSG message = {};
    while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
      if (message.message == WM_QUIT)
      {
        return false;
      }

      if (message.message == WM_KEYDOWN && message.wParam == VK_ESCAPE)
      {
        return false;
      }

      if (message.message == WM_MOUSEWHEEL)
      {
        FGUI::Inject::External::OnMouseWheel(message.wParam);
      }

      ::TranslateMessage(&message);
      ::DispatchMessageW(&message);
    }

    HWND overlay = FGUI::Inject::External::OverlayWindow();
    return overlay && ::IsWindow(overlay);
  }

  void Frame(const std::function<void()> &drawUi)
  {
    if (g_ready)
    {
      FGUI::Inject::External::Frame(drawUi);
    }
  }

  void ShutdownRenderer()
  {
    if (!g_ready)
    {
      return;
    }

    FGUI::Inject::External::Shutdown();
    g_ready = false;
  }

} // namespace FguiDemo