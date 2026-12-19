//
// FGUI - feature rich graphical user interface
//

// library includes
#include "label.hpp"
#include "container.hpp"

#include "../platform.hpp"

namespace FGUI
{

  CLabel::CLabel()
  {
    m_strTitle = "Label";
    m_anyFont = 0;
    m_strLink = "";
    m_fnctCallback = nullptr;
    m_bCustomColor = false;
    m_clrLabel = {180, 25, 25};
    m_strTooltip = "";
    m_nStyle = static_cast<int>(LABEL_STYLE::NORMAL);
    m_nType = static_cast<int>(WIDGET_TYPE::LABEL);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE);
  }

  void CLabel::AddCallback(std::function<void()> callback)
  {
    m_fnctCallback = callback;
  }

  void CLabel::AddLinkCallback(std::string href)
  {
    m_strLink = href;
  }

  bool CLabel::HasAction()
  {
    return m_nStyle == static_cast<int>(LABEL_STYLE::LINK) && (static_cast<bool>(m_fnctCallback) || !m_strLink.empty());
  }

  namespace
  {
    bool IsWebAddress(const std::string& href)
    {
      return href.rfind("http://", 0) == 0 || href.rfind("https://", 0) == 0 || href.rfind("www.", 0) == 0;
    }
  }

  void OpenBrowser(const std::string& url)
  {
    OpenUrl(url);
  }

  void CLabel::SetStyle(FGUI::LABEL_STYLE style)
  {
    m_nStyle = static_cast<int>(style);
  }

  FGUI::FONT CLabel::GetLabelStyleFont()
  {
    switch (m_nStyle)
    {
    case static_cast<int>(LABEL_STYLE::SEPARATOR):
      return GetAlternativeFont();
    case static_cast<int>(LABEL_STYLE::LINK):
    {
      const int flags = m_iFontFlags | static_cast<int>(FONT_FLAG::UNDERLINE);
      if (flags == m_iFontFlags)
      {
        return m_anyFont;
      }

      FGUI::FONT font = 0;
      FGUI::RENDER.CreateFont(font, m_strFontFamily, static_cast<int>(m_uiFontSize), m_bFontBold, flags);
      return font != 0 ? font : m_anyFont;
    }
    default:
      return m_anyFont;
    }
  }

  void CLabel::SetColor(FGUI::COLOR color)
  {
    m_clrLabel = color;
    m_bCustomColor = true;
  }

  FGUI::COLOR CLabel::GetColor()
  {
    if (m_bCustomColor)
    {
      return m_clrLabel;
    }

    return FGUI::STYLE.Accent();
  }

  int CLabel::GetStyle()
  {
    return m_nStyle;
  }

  void CLabel::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
    const FGUI::FONT drawFont = GetLabelStyleFont();

    switch (m_nStyle)
    {
    case static_cast<int>(LABEL_STYLE::COLORED):
      FGUI::RENDER.Text(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, drawFont, GetColor(), m_strTitle);
      break;
    case static_cast<int>(LABEL_STYLE::LINK):
    {
      const FGUI::COLOR clrLink = {0, 0, 238};
      FGUI::RENDER.Text(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, drawFont, clrLink, m_strTitle);
      break;
    }
    case static_cast<int>(LABEL_STYLE::SEPARATOR):
      FGUI::RENDER.Text(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, drawFont, FGUI::STYLE.Accent(), m_strTitle);
      FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) + 10, arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2), 250, 1, FGUI::STYLE.Accent());
      break;
    default:
      FGUI::RENDER.Text(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, drawFont, FGUI::STYLE.Text(), m_strTitle);
      break;
    }

    IGNORE_ARGS(status);
  }

  void CLabel::Update()
  {
    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(GetLabelStyleFont(), m_strTitle);

    m_dmSize = {dmTitleTextSize.m_iWidth, dmTitleTextSize.m_iHeight};
  }

  void CLabel::Input()
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    // check if the label is a link
    if (m_nStyle == static_cast<int>(LABEL_STYLE::LINK) && FGUI::INPUT.IsCursorInArea(arWidgetRegion))
    {
      if (m_fnctCallback)
      {
        m_fnctCallback();
      }

      if (m_strLink.empty())
      {
        return;
      }

      if (IsWebAddress(m_strLink))
      {
        OpenBrowser(m_strLink);
        return;
      }

      if (const auto pWindow = std::dynamic_pointer_cast<FGUI::CContainer>(GetWindowContainer()))
      {
        pWindow->SelectTab(m_strLink);
      }
    }
  }

  void CLabel::Save(nlohmann::json &module)
  {
    IGNORE_ARGS(module);
  }

  void CLabel::Load(nlohmann::json &module)
  {
    IGNORE_ARGS(module);
  }

} // namespace FGUI