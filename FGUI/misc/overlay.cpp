//
// FGUI - feature rich graphical user interface
//

#include "overlay.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <tlhelp32.h>

#include "../input/input.hpp"
#include "../renderer/d3d12.hpp"

namespace FGUI
{
  namespace
  {
    struct SSearch
    {
      unsigned int m_uiPid = 0;
      HWND m_hBest = nullptr;
      int m_iArea = 0;
      std::string m_strTitle;
    };

    bool SameText(const std::string &left, const std::string &right)
    {
      if (left.size() != right.size())
      {
        return false;
      }

      for (std::size_t i = 0; i < left.size(); ++i)
      {
        if (std::tolower(static_cast<unsigned char>(left[i])) != std::tolower(static_cast<unsigned char>(right[i])))
        {
          return false;
        }
      }

      return true;
    }

    bool HasText(const std::string &haystack, const std::string &needle)
    {
      if (needle.empty() || haystack.size() < needle.size())
      {
        return false;
      }

      std::string left = haystack;
      std::string right = needle;
      std::transform(left.begin(), left.end(), left.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
      std::transform(right.begin(), right.end(), right.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
      return left.find(right) != std::string::npos;
    }

    BOOL CALLBACK EnumTitle(HWND window, LPARAM param)
    {
      auto *search = reinterpret_cast<SSearch *>(param);
      if (!::IsWindowVisible(window))
      {
        return TRUE;
      }

      char title[512] = {};
      ::GetWindowTextA(window, title, sizeof(title));
      if (HasText(title, search->m_strTitle))
      {
        search->m_hBest = window;
        return FALSE;
      }

      return TRUE;
    }

    BOOL CALLBACK EnumProcess(HWND window, LPARAM param)
    {
      auto *search = reinterpret_cast<SSearch *>(param);
      DWORD pid = 0;
      ::GetWindowThreadProcessId(window, &pid);
      if (pid != search->m_uiPid || !::IsWindowVisible(window) || ::GetWindow(window, GW_OWNER))
      {
        return TRUE;
      }

      RECT client = {};
      ::GetClientRect(window, &client);
      const int iArea = (client.right - client.left) * (client.bottom - client.top);
      if (iArea > search->m_iArea)
      {
        search->m_hBest = window;
        search->m_iArea = iArea;
      }

      return TRUE;
    }
  }

  HWND COverlay::FindTitle(const std::string &title)
  {
    HWND window = ::FindWindowA(nullptr, title.c_str());
    if (window)
    {
      return window;
    }

    SSearch search;
    search.m_strTitle = title;
    ::EnumWindows(&EnumTitle, reinterpret_cast<LPARAM>(&search));
    return search.m_hBest;
  }

  HWND COverlay::FindProcessWindow(unsigned int pid)
  {
    SSearch search;
    search.m_uiPid = pid;
    ::EnumWindows(&EnumProcess, reinterpret_cast<LPARAM>(&search));
    return search.m_hBest;
  }

  unsigned int COverlay::FindProcessId(const std::string &process)
  {
    HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
      return 0;
    }

    PROCESSENTRY32W entry = {};
    entry.dwSize = sizeof(entry);
    unsigned int pid = 0;

    if (::Process32FirstW(snapshot, &entry))
    {
      do
      {
        char name[MAX_PATH] = {};
        ::WideCharToMultiByte(CP_ACP, 0, entry.szExeFile, -1, name, MAX_PATH, nullptr, nullptr);
        if (SameText(name, process) || HasText(name, process))
        {
          pid = entry.th32ProcessID;
          break;
        }
      } while (::Process32NextW(snapshot, &entry));
    }

    ::CloseHandle(snapshot);
    return pid;
  }

  LRESULT CALLBACK COverlay::WndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
  {
    if (message == WM_MOUSEWHEEL)
    {
      INPUT.AddWheel(GET_WHEEL_DELTA_WPARAM(wparam));
      return 0;
    }

    if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT)
    {
      ::SetCursor(nullptr);
      return TRUE;
    }

    if (message == WM_DESTROY)
    {
      ::PostQuitMessage(0);
      return 0;
    }

    return ::DefWindowProcW(window, message, wparam, lparam);
  }

  bool COverlay::Attach(HWND window)
  {
    if (!window || !::IsWindow(window))
    {
      return false;
    }

    Release();

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &COverlay::WndProc;
    windowClass.hInstance = ::GetModuleHandleW(nullptr);
    windowClass.hCursor = ::LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = L"FGUI_OVERLAY";
    ::RegisterClassExW(&windowClass);

    RECT client = {};
    ::GetClientRect(window, &client);
    ::POINT origin = {0, 0};
    ::ClientToScreen(window, &origin);
    const int iWidth = client.right - client.left;
    const int iHeight = client.bottom - client.top;

    m_hOverlay = ::CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, windowClass.lpszClassName, L"FGUI Overlay", WS_POPUP, origin.x, origin.y, iWidth > 0 ? iWidth : 1, iHeight > 0 ? iHeight : 1, nullptr, nullptr, windowClass.hInstance, nullptr);
    if (!m_hOverlay)
    {
      return false;
    }

    if (!RENDER.Initialize(m_hOverlay))
    {
      ::DestroyWindow(m_hOverlay);
      m_hOverlay = nullptr;
      return false;
    }

    m_hTarget = window;
    RENDER.SetBackdrop(m_hTarget);
    ::ShowWindow(m_hOverlay, SW_SHOWNOACTIVATE);
    return Follow();
  }

  bool COverlay::Hijack(HWND window)
  {
    return Attach(window);
  }

  bool COverlay::Hijack(std::string title)
  {
    return Attach(FindTitle(title));
  }

  bool COverlay::HijackProcess(unsigned int pid)
  {
    return Attach(FindProcessWindow(pid));
  }

  bool COverlay::HijackProcess(std::string process)
  {
    return Attach(FindProcessWindow(FindProcessId(process)));
  }

  void COverlay::Release()
  {
    const HWND overlay = m_hOverlay;
    m_hTarget = nullptr;
    m_hOverlay = nullptr;
    RENDER.SetBackdrop(nullptr);
    RENDER.Shutdown();

    if (overlay && ::IsWindow(overlay))
    {
      ::DestroyWindow(overlay);
    }
  }

  bool COverlay::Follow()
  {
    if (!m_hTarget || !m_hOverlay || !::IsWindow(m_hTarget) || !::IsWindow(m_hOverlay))
    {
      return false;
    }

    if (::IsIconic(m_hTarget) || !::IsWindowVisible(m_hTarget))
    {
      ::ShowWindow(m_hOverlay, SW_HIDE);
      return true;
    }

    RECT client = {};
    ::GetClientRect(m_hTarget, &client);
    ::POINT origin = {0, 0};
    ::ClientToScreen(m_hTarget, &origin);
    const int iWidth = client.right - client.left;
    const int iHeight = client.bottom - client.top;
    if (iWidth <= 0 || iHeight <= 0)
    {
      return true;
    }

    ::SetWindowPos(m_hOverlay, HWND_TOPMOST, origin.x, origin.y, iWidth, iHeight, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    RENDER.SetBackdrop(m_hTarget);
    RENDER.Resize(static_cast<unsigned int>(iWidth), static_cast<unsigned int>(iHeight));
    return true;
  }

  HWND COverlay::GetTarget() const
  {
    return m_hTarget;
  }

  HWND COverlay::GetWindow() const
  {
    return m_hOverlay;
  }

} // namespace FGUI
