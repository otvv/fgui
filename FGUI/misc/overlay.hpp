//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_OVERLAY_HH
#define FGUI_OVERLAY_HH

#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef CreateFont
#undef CreateFont
#endif
#endif

namespace FGUI
{
  // Sits on top of another window and drives FGUI's renderer. Call Follow every frame.
  class COverlay
  {
  public:
    // Cover this window with FGUI's overlay.
    bool Hijack(HWND window);

    // Find a window by its title and cover it.
    bool Hijack(std::string title);

    // Find the main window of this process and cover it.
    bool HijackProcess(unsigned int pid);

    // Find a running process by its exe name (game.exe) and cover its main window.
    bool HijackProcess(std::string process);

    void Release();

    // Match the target's size and position. Returns false when the target is gone.
    bool Follow();

    HWND GetTarget() const;
    HWND GetWindow() const;

  private:
    bool Attach(HWND window);
    static HWND FindTitle(const std::string &title);
    static HWND FindProcessWindow(unsigned int pid);
    static unsigned int FindProcessId(const std::string &process);
    static LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    HWND m_hTarget = nullptr;
    HWND m_hOverlay = nullptr;
  };

  inline COverlay OVERLAY;

} // namespace FGUI

#endif // FGUI_OVERLAY_HH
