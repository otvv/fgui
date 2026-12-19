//
// FGUI - feature rich graphical user interface
//

// library includes
#include "checkbox.hpp"

namespace FGUI
{

  CCheckBox::CCheckBox()
  {
    m_strTitle = "CheckBox";
    m_dmSize = { 16, 16 };
    m_anyFont = 0;
    m_strTooltip = "";
    m_bIsChecked = false;
    m_fnctCallback = nullptr;
    m_nType = static_cast<int>(WIDGET_TYPE::CHECKBOX);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CCheckBox::SetState(bool onoff)
  {
    m_bIsChecked = onoff;
  }

  bool CCheckBox::GetState()
  {
    return m_bIsChecked;
  }

  void CCheckBox::AddCallback(std::function<void()> callback)
  {
    m_fnctCallback = callback;
  }

  void CCheckBox::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = { GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight };

    const bool hot = status == FGUI::WIDGET_STATUS::HOVERED;
    FGUI::RENDER.Rectangle(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, (arWidgetRegion.m_iRight - 2), (arWidgetRegion.m_iBottom - 2), hot ? FGUI::STYLE.Accent() : FGUI::STYLE.Border());
    FGUI::RENDER.Rectangle(arWidgetRegion.m_iLeft + 1, arWidgetRegion.m_iTop + 1, (arWidgetRegion.m_iRight - 4), (arWidgetRegion.m_iBottom - 4), m_bIsChecked ? FGUI::STYLE.Accent() : FGUI::STYLE.Field());

    // checkbox label
    FGUI::RENDER.Text(arWidgetRegion.m_iLeft + (arWidgetRegion.m_iRight + 5), arWidgetRegion.m_iTop, m_anyFont, FGUI::STYLE.Text(), m_strTitle);
  }

  void CCheckBox::Update()
  {
    m_dmSize = { 16, 16 }; // this is required to keep the widget from being padded on Containers
    
    if (m_bIsChecked)
    {
      if (m_fnctCallback)
      {
        // call function
        m_fnctCallback();
      }
    }
  }

  void CCheckBox::Input()
  {
    m_bIsChecked = !m_bIsChecked;
  }

  FGUI::AREA CCheckBox::InteractiveArea()
  {
    const FGUI::POINT ptPosition = GetAbsolutePosition();
    const FGUI::DIMENSION dmTitle = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);
    return {ptPosition.m_iX, ptPosition.m_iY, m_dmSize.m_iWidth + dmTitle.m_iWidth + 5, m_dmSize.m_iHeight};
  }

  void CCheckBox::Save(nlohmann::json& module)
  {
    module[ConfigKey()] = m_bIsChecked;
  }

  void CCheckBox::Load(nlohmann::json& module)
  {
    const std::string key = ConfigKey();
    if (module.contains(key))
    {
      m_bIsChecked = module[key];
    }
  }

  void CCheckBox::Tooltip()
  {
    if (!m_bIsChecked)
    {
      CWidgets::Tooltip();
    }
  }

} // namespace FGUI