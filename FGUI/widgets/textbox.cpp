//
// FGUI - feature rich graphical user interface
//

// library includes
#include "textbox.hpp"
#include "container.hpp"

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

  CTextBox::CTextBox()
  {
    m_strTitle = "TextBox";
    m_dmSize = {150, 20};
    m_bIsGettingKey = false;
    m_strCustomText = "";
    m_uiLength = 24;
    m_anyFont = 0;
    m_uiInputPos = 0;
    m_strTooltip = "";
    m_bIsTextSelected = false;
    m_uiHeldKey = 0;
    m_uiRepeatDelay = 0;
    m_ullNextRepeat = 0;
    m_nStyle = static_cast<int>(TEXTBOX_STYLE::NORMAL);
    m_nType = static_cast<int>(WIDGET_TYPE::TEXTBOX);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CTextBox::SetText(std::string text)
  {
    m_strCustomText = text;
  }

  std::string CTextBox::GetText()
  {
    return m_strCustomText;
  }

  bool CTextBox::IsEditing() const
  {
    return m_bIsGettingKey;
  }

  void CTextBox::SetLength(unsigned int length)
  {
    m_uiLength = length;
  }

  void CTextBox::SetStyle(FGUI::TEXTBOX_STYLE style)
  {
    m_nStyle = static_cast<int>(style);
  }

  void CTextBox::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);
    FGUI::DIMENSION dmTypedTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strCustomText);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, status == FGUI::WIDGET_STATUS::HOVERED || m_bIsGettingKey);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, m_anyFont, FGUI::STYLE.Text(), m_strTitle);

    const int iTextX = arWidgetRegion.m_iLeft + 10;
    const int iTextY = arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (dmTitleTextSize.m_iHeight / 2);

    // textbox typed text
    switch (m_nStyle)
    {
    case static_cast<int>(FGUI::TEXTBOX_STYLE::UPPERCASE):
      std::transform(m_strCustomText.begin(), m_strCustomText.end(), m_strCustomText.begin(), ::toupper);
      FGUI::RENDER.Text(iTextX, iTextY, m_anyFont, FGUI::STYLE.Text(), m_strCustomText);
      break;
    case static_cast<int>(FGUI::TEXTBOX_STYLE::PASSWORD):
      FGUI::RENDER.Text(iTextX, iTextY, m_anyFont, FGUI::STYLE.Text(), std::string(m_strCustomText.length(), '*'));
      break;
    default:
      FGUI::RENDER.Text(iTextX, iTextY, m_anyFont, FGUI::STYLE.Text(), m_strCustomText);
      break;
    }

    if (m_bIsGettingKey && !m_bIsTextSelected)
    {
      // temporary text that we will use to calculate caret position
      const std::string strTemporaryText = m_nStyle == static_cast<int>(FGUI::TEXTBOX_STYLE::PASSWORD) ? std::string(m_uiInputPos, '*') : m_strCustomText.substr(0, std::min<std::size_t>(m_uiInputPos, m_strCustomText.size()));

      // temporary text size
      FGUI::DIMENSION strTemporaryTextSize = FGUI::RENDER.GetTextSize(m_anyFont, strTemporaryText);

      // draw caret
      FGUI::RENDER.Rectangle(iTextX + (strTemporaryTextSize.m_iWidth + 1), iTextY, 1, dmTitleTextSize.m_iHeight, FGUI::STYLE.Text());
    }

    // selected text rectangle
    if (m_bIsTextSelected && m_strCustomText.length() > 0)
    {
      FGUI::RENDER.Rectangle(iTextX, iTextY, dmTypedTextSize.m_iWidth, dmTypedTextSize.m_iHeight, {38, 165, 255, 100});
    }
  }

  std::string CTextBox::KeyText(unsigned int key) const
  {
    return FGUI::KeyFromTable(m_ksStrings.m_strVirtualKeyCodes, key);
  }

  int CTextBox::Repeat(unsigned int key, bool accelerate)
  {
    if (!FGUI::INPUT.IsKeyHeld(key))
    {
      if (m_uiHeldKey == key)
      {
        m_uiHeldKey = 0;
      }
      return 0;
    }

    const std::uint64_t now = ::GetTickCount64();
    if (FGUI::INPUT.IsKeyPressed(key))
    {
      m_uiHeldKey = key;
      m_uiRepeatDelay = accelerate ? 90u : 40u;
      m_ullNextRepeat = now + 380;
      return 1;
    }

    if (m_uiHeldKey != key || now < m_ullNextRepeat)
    {
      return 0;
    }

    if (accelerate && m_uiRepeatDelay > 16u)
    {
      m_uiRepeatDelay -= 8u;
    }

    m_ullNextRepeat = now + m_uiRepeatDelay;
    return 2;
  }

  void CTextBox::Remember()
  {
    if (m_prgstrBackupText.empty() || m_prgstrBackupText.back() != m_strCustomText)
    {
      m_prgstrBackupText.push_back(m_strCustomText);
    }

    if (m_prgstrBackupText.size() > 32)
    {
      m_prgstrBackupText.erase(m_prgstrBackupText.begin());
    }
  }

  void CTextBox::InsertText(const std::string &text)
  {
    std::string incoming = text;
    if (m_nStyle == static_cast<int>(TEXTBOX_STYLE::UPPERCASE))
    {
      std::transform(incoming.begin(), incoming.end(), incoming.begin(), ::toupper);
    }

    std::string filtered;
    filtered.reserve(incoming.size());
    for (unsigned char character : incoming)
    {
      if (character >= 32 && character < 127)
      {
        filtered.push_back(static_cast<char>(character));
      }
    }

    if (filtered.empty() || (!m_bIsTextSelected && m_strCustomText.length() >= m_uiLength))
    {
      return;
    }

    Remember();

    if (m_bIsTextSelected)
    {
      m_strCustomText.clear();
      m_uiInputPos = 0;
      m_bIsTextSelected = false;
    }

    if (m_strCustomText.length() >= m_uiLength)
    {
      return;
    }

    const std::size_t room = m_uiLength - m_strCustomText.length();
    if (filtered.length() > room)
    {
      filtered.resize(room);
    }

    Remember();
    m_strCustomText.insert(m_uiInputPos, filtered);
    m_uiInputPos += static_cast<unsigned int>(filtered.length());
  }

  void CTextBox::DeleteBackward(bool record)
  {
    if (m_bIsTextSelected)
    {
      if (record)
      {
        Remember();
      }
      m_strCustomText.clear();
      m_uiInputPos = 0;
      m_bIsTextSelected = false;
      return;
    }

    if (m_uiInputPos == 0 || m_strCustomText.empty())
    {
      return;
    }

    if (record)
    {
      Remember();
    }

    --m_uiInputPos;
    m_strCustomText.erase(m_uiInputPos, 1);
  }

  void CTextBox::DeleteForward(bool record)
  {
    if (m_bIsTextSelected)
    {
      DeleteBackward(record);
      return;
    }

    if (m_uiInputPos >= m_strCustomText.length())
    {
      return;
    }

    if (record)
    {
      Remember();
    }

    m_strCustomText.erase(m_uiInputPos, 1);
  }

  void CTextBox::MoveCaret(int direction)
  {
    if (m_bIsTextSelected)
    {
      m_bIsTextSelected = false;
      m_uiInputPos = direction < 0 ? 0u : static_cast<unsigned int>(m_strCustomText.length());
      return;
    }

    if (direction < 0 && m_uiInputPos > 0)
    {
      --m_uiInputPos;
    }
    else if (direction > 0 && m_uiInputPos < m_strCustomText.length())
    {
      ++m_uiInputPos;
    }
  }

  void CTextBox::MoveWord(int direction)
  {
    m_bIsTextSelected = false;

    if (direction < 0)
    {
      while (m_uiInputPos > 0 && std::isspace(static_cast<unsigned char>(m_strCustomText[m_uiInputPos - 1])))
      {
        --m_uiInputPos;
      }
      while (m_uiInputPos > 0 && !std::isspace(static_cast<unsigned char>(m_strCustomText[m_uiInputPos - 1])))
      {
        --m_uiInputPos;
      }
      return;
    }

    while (m_uiInputPos < m_strCustomText.length() && std::isspace(static_cast<unsigned char>(m_strCustomText[m_uiInputPos])))
    {
      ++m_uiInputPos;
    }
    while (m_uiInputPos < m_strCustomText.length() && !std::isspace(static_cast<unsigned char>(m_strCustomText[m_uiInputPos])))
    {
      ++m_uiInputPos;
    }
  }

  void CTextBox::Copy() const
  {
#ifdef _WIN32
    if (m_strCustomText.empty())
    {
      return;
    }

    const int chars = ::MultiByteToWideChar(CP_UTF8, 0, m_strCustomText.c_str(), -1, nullptr, 0);
    if (chars <= 0)
    {
      return;
    }

    HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(chars) * sizeof(wchar_t));
    if (!memory)
    {
      return;
    }

    wchar_t *buffer = static_cast<wchar_t *>(::GlobalLock(memory));
    if (!buffer)
    {
      ::GlobalFree(memory);
      return;
    }

    ::MultiByteToWideChar(CP_UTF8, 0, m_strCustomText.c_str(), -1, buffer, chars);
    ::GlobalUnlock(memory);

    if (!::OpenClipboard(FGUI::RENDER.Window()))
    {
      ::GlobalFree(memory);
      return;
    }

    ::EmptyClipboard();
    if (!::SetClipboardData(CF_UNICODETEXT, memory))
    {
      ::GlobalFree(memory);
    }
    ::CloseClipboard();
#else
    IGNORE_ARGS(m_strCustomText);
#endif
  }

  void CTextBox::Paste()
  {
#ifdef _WIN32
    if (!::OpenClipboard(FGUI::RENDER.Window()))
    {
      return;
    }

    std::string text;
    if (HANDLE data = ::GetClipboardData(CF_UNICODETEXT))
    {
      if (const wchar_t *buffer = static_cast<const wchar_t *>(::GlobalLock(data)))
      {
        const int bytes = ::WideCharToMultiByte(CP_UTF8, 0, buffer, -1, nullptr, 0, nullptr, nullptr);
        if (bytes > 1)
        {
          text.resize(static_cast<std::size_t>(bytes - 1));
          ::WideCharToMultiByte(CP_UTF8, 0, buffer, -1, text.data(), bytes, nullptr, nullptr);
        }
        ::GlobalUnlock(data);
      }
    }

    ::CloseClipboard();
    InsertText(text);
#else
    return;
#endif
  }

  void CTextBox::Cut()
  {
    if (m_strCustomText.empty())
    {
      return;
    }

    Copy();
    m_bIsTextSelected = true;
    DeleteBackward(true);
  }

  void CTextBox::Undo()
  {
    if (m_prgstrBackupText.empty())
    {
      return;
    }

    m_strCustomText = m_prgstrBackupText.back();
    m_prgstrBackupText.pop_back();
    m_uiInputPos = static_cast<unsigned int>(m_strCustomText.length());
    m_bIsTextSelected = false;
  }

  void CTextBox::Update()
  {
    if (m_bIsGettingKey)
    {
      const bool control = FGUI::INPUT.IsKeyHeld(KEY_LCONTROL) || FGUI::INPUT.IsKeyHeld(KEY_RCONTROL);

      if (FGUI::INPUT.IsKeyPressed(KEY_ESCAPE) || FGUI::INPUT.IsKeyPressed(KEY_ENTER))
      {
        m_bIsGettingKey = false;
        m_bIsTextSelected = false;
      }
      else if (control)
      {
        if (FGUI::INPUT.IsKeyPressed(KEY_A))
        {
          m_bIsTextSelected = !m_strCustomText.empty();
          m_uiInputPos = static_cast<unsigned int>(m_strCustomText.length());
        }
        else if (FGUI::INPUT.IsKeyPressed(KEY_C))
        {
          Copy();
        }
        else if (FGUI::INPUT.IsKeyPressed(KEY_X))
        {
          Cut();
        }
        else if (FGUI::INPUT.IsKeyPressed(KEY_V))
        {
          Paste();
        }
        else if (FGUI::INPUT.IsKeyPressed(KEY_Z))
        {
          Undo();
        }
        else if (Repeat(KEY_LEFT, false))
        {
          MoveWord(-1);
        }
        else if (Repeat(KEY_RIGHT, false))
        {
          MoveWord(1);
        }
      }
      else if (const int backspace = Repeat(KEY_BACKSPACE, true))
      {
        DeleteBackward(backspace == 1);
      }
      else if (const int erase = Repeat(KEY_DELETE, true))
      {
        DeleteForward(erase == 1);
      }
      else if (Repeat(KEY_LEFT, false))
      {
        MoveCaret(-1);
      }
      else if (Repeat(KEY_RIGHT, false))
      {
        MoveCaret(1);
      }
      else if (FGUI::INPUT.IsKeyPressed(KEY_HOME))
      {
        m_bIsTextSelected = false;
        m_uiInputPos = 0;
      }
      else if (FGUI::INPUT.IsKeyPressed(KEY_END))
      {
        m_bIsTextSelected = false;
        m_uiInputPos = static_cast<unsigned int>(m_strCustomText.length());
      }
      else if (Repeat(KEY_SPACE, false))
      {
        InsertText(" ");
      }
      else
      {
        for (unsigned int key = 48; key < 223; ++key)
        {
          std::string typed = KeyText(key);
          if (typed.length() != 1 || !Repeat(key, false))
          {
            continue;
          }

          if (FGUI::INPUT.IsKeyHeld(KEY_LSHIFT) || FGUI::INPUT.IsKeyHeld(KEY_RSHIFT))
          {
            std::transform(typed.begin(), typed.end(), typed.begin(), ::toupper);
          }

          InsertText(typed);
        }
      }
    }

    // stop receiving input if another widget is being focused
    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget())
      {
        m_bIsGettingKey = false;
        m_bIsTextSelected = false;
      }
    }
  }

  void CTextBox::Input()
  {
    m_bIsGettingKey = !m_bIsGettingKey;

    if (m_bIsGettingKey)
    {
      m_uiInputPos = m_strCustomText.length();
      m_bIsTextSelected = false;
    }
  }

  void CTextBox::Save(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName] = m_strCustomText;
  }

  void CTextBox::Load(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    // change widget text to the one stored on file
    if (module.contains(strFormatedWidgetName))
    {
      m_strCustomText = module[strFormatedWidgetName];
    }
  }

  void CTextBox::Tooltip()
  {
    if (m_strTooltip.length() > 1 && !m_bIsGettingKey)
    {
      FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);

      FGUI::AREA arTooltipRegion = {(FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10)};

      FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
      FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
                        arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
    }
  }

} // namespace FGUI