//
// FGUI - feature rich graphical user interface
//

// library includes
#include "textbox.hpp"
#include "container.hpp"

#include "../internal/clock.hpp"
#include "../platform.hpp"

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
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::FOCUSABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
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

  bool CTextBox::RetainsFocus() const
  {
    if (const auto pContainer = GetParentContainer())
    {
      return pContainer->GetFocusedWidget().get() == this;
    }

    return false;
  }

  void CTextBox::OnFocusLost()
  {
    m_bIsGettingKey = false;
    m_bIsTextSelected = false;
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

    const FGUI::FONT drawFont = GetAlternativeFont();

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(drawFont, m_strTitle);
    FGUI::DIMENSION dmTypedTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strCustomText);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, status == FGUI::WIDGET_STATUS::HOVERED || m_bIsGettingKey);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, drawFont, FGUI::STYLE.Text(), m_strTitle);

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
    return FGUI::KeyChar(key);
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

    const std::uint64_t now = NowMs();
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
    if (!m_strCustomText.empty())
    {
      ClipboardSet(m_strCustomText);
    }
  }

  void CTextBox::Paste()
  {
    InsertText(ClipboardGet());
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
    const auto pContainer = GetParentContainer();
    if (pContainer && pContainer->GetFocusedWidget() != shared_from_this())
    {
      m_bIsGettingKey = false;
      m_bIsTextSelected = false;
    }

    if (m_bIsGettingKey)
    {
      const bool control = FGUI::INPUT.IsKeyHeld(KEY_LCONTROL) || FGUI::INPUT.IsKeyHeld(KEY_RCONTROL);

      if (FGUI::INPUT.IsKeyPressed(KEY_ESCAPE) || FGUI::INPUT.IsKeyPressed(KEY_ENTER))
      {
        m_bIsGettingKey = false;
        m_bIsTextSelected = false;
        if (pContainer && pContainer->GetFocusedWidget().get() == this)
        {
          pContainer->SetFocusedWidget(nullptr);
        }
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
  }

  void CTextBox::Input()
  {
    m_bIsGettingKey = true;

    if (m_bIsGettingKey)
    {
      m_uiInputPos = m_strCustomText.length();
      m_bIsTextSelected = false;
    }
  }

  void CTextBox::Save(nlohmann::json &module)
  {
    module[ConfigKey()] = m_strCustomText;
  }

  void CTextBox::Load(nlohmann::json &module)
  {
    const std::string key = ConfigKey();
    if (module.contains(key))
    {
      m_strCustomText = module[key];
    }
  }

  void CTextBox::Tooltip()
  {
    if (!m_bIsGettingKey)
    {
      CWidgets::Tooltip();
    }
  }

} // namespace FGUI