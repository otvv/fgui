//
// FGUI - feature rich graphical user interface
//

// library includes
#include "button.hpp"

namespace FGUI
{

  CButton::CButton()
  {
    m_strTitle = "Button";
    m_dmSize = {100, 25};
    m_strTooltip = "";
    m_anyFont = 0;
    m_fnctCallback = nullptr;
    m_nType = static_cast<int>(WIDGET_TYPE::BUTTON);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE);
  }

  void CButton::AddCallback(std::function<void()> callback)
  {
    m_fnctCallback = callback;
  }

  void CButton::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    const FGUI::FONT drawFont = GetAlternativeFont();

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(drawFont, m_strTitle);

    const bool hot = status == FGUI::WIDGET_STATUS::HOVERED;
    FGUI::STYLE.Button(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, hot);

    // button label
    FGUI::RENDER.Text(arWidgetRegion.m_iLeft + (arWidgetRegion.m_iRight / 2) - (dmTitleTextSize.m_iWidth / 2),
                      arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (dmTitleTextSize.m_iHeight / 2), drawFont, FGUI::STYLE.Text(), m_strTitle);
  }

  void CButton::Update()
  {
  }

  void CButton::Input()
  {
    if (m_fnctCallback)
    {
      // call function
      m_fnctCallback();
    }
  }

  void CButton::Save(nlohmann::json &module)
  {
    IGNORE_ARGS(module);
  }

  void CButton::Load(nlohmann::json &module)
  {
    IGNORE_ARGS(module);
  }

} // namespace FGUI