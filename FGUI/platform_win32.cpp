//
// FGUI - Win32 clipboard and URL launch
//

#include "platform.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <cstring>

namespace FGUI
{
  namespace
  {
    std::wstring Utf8ToWide(const std::string &text)
    {
      if (text.empty())
      {
        return {};
      }

      const int length = ::MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
      if (length <= 1)
      {
        return {};
      }

      std::wstring wide(static_cast<std::size_t>(length - 1), L'\0');
      ::MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), length);
      return wide;
    }

    std::string WideToUtf8(const wchar_t *text)
    {
      if (!text || text[0] == L'\0')
      {
        return {};
      }

      const int bytes = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
      if (bytes <= 1)
      {
        return {};
      }

      std::string utf8(static_cast<std::size_t>(bytes - 1), '\0');
      ::WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8.data(), bytes, nullptr, nullptr);
      return utf8;
    }
  } // namespace

  bool ClipboardSet(const std::string &utf8)
  {
    const std::wstring wide = Utf8ToWide(utf8);
    if (wide.empty() && !utf8.empty())
    {
      return false;
    }

    const SIZE_T bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory)
    {
      return false;
    }

    void *buffer = ::GlobalLock(memory);
    if (!buffer)
    {
      ::GlobalFree(memory);
      return false;
    }

    memcpy(buffer, wide.c_str(), bytes);
    ::GlobalUnlock(memory);

    if (!::OpenClipboard(nullptr))
    {
      ::GlobalFree(memory);
      return false;
    }

    ::EmptyClipboard();
    const bool stored = ::SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
    if (!stored)
    {
      ::GlobalFree(memory);
    }
    ::CloseClipboard();
    return stored;
  }

  std::string ClipboardGet()
  {
    if (!::OpenClipboard(nullptr))
    {
      return {};
    }

    std::string text;
    if (HANDLE data = ::GetClipboardData(CF_UNICODETEXT))
    {
      if (const wchar_t *buffer = static_cast<const wchar_t *>(::GlobalLock(data)))
      {
        text = WideToUtf8(buffer);
        ::GlobalUnlock(data);
      }
    }

    ::CloseClipboard();
    return text;
  }

  std::string FontDirectory()
  {
    char windir[MAX_PATH] = {};
    if (::GetEnvironmentVariableA("WINDIR", windir, MAX_PATH) == 0)
    {
      return {};
    }

    return std::string(windir) + "\\Fonts";
  }

  void OpenUrl(const std::string &url)
  {
    std::string target = url;
    if (target.rfind("www.", 0) == 0)
    {
      target.insert(0, "https://");
    }

    const std::wstring wide = Utf8ToWide(target);
    if (!wide.empty())
    {
      ::ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
  }
} // namespace FGUI
