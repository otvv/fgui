//
// FGUI - feature rich graphical user interface
//

// library includes
#include "keybinder.hpp"
#include "container.hpp"

namespace FGUI
{

  CKeyBinder::CKeyBinder()
  {
    m_strTitle = "KeyBinder";
    m_anyFont = 0;
    m_dmSize = { 150, 20 };
    m_uiKey = 0;
    m_strStatus = "None";
    m_bIsGettingKey = false;
    m_bToggled = false;
    m_strTooltip = "";
    m_nStyle = static_cast<int>(KEY_BINDER_STYLE::HOLD);
    m_nType = static_cast<int>(WIDGET_TYPE::KEYBINDER);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CKeyBinder::SetKey(unsigned int key_code)
  {
    m_uiKey = key_code;
  }

  bool CKeyBinder::GetKey()
  {
    switch (m_nStyle)
    {
    case static_cast<int>(FGUI::KEY_BINDER_STYLE::HOLD):
      return FGUI::INPUT.IsKeyHeld(m_uiKey);
    case static_cast<int>(FGUI::KEY_BINDER_STYLE::CLICK):
      return FGUI::INPUT.IsKeyPressed(m_uiKey);
    case static_cast<int>(FGUI::KEY_BINDER_STYLE::TOGGLE):
      if (FGUI::INPUT.IsKeyPressed(m_uiKey))
      {
        m_bToggled = !m_bToggled;
      }

      return m_bToggled;
    default:
      return false;
    }
  }

  void CKeyBinder::SetStyle(FGUI::KEY_BINDER_STYLE style)
  {
    m_nStyle = static_cast<int>(style);
  }

  void CKeyBinder::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = { GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight };

    m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, status == FGUI::WIDGET_STATUS::HOVERED || m_bIsGettingKey);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, m_anyFont, FGUI::STYLE.Text(), m_strTitle);

    m_strStatus = m_uiKey == 0 ? "None" : FGUI::KeyFromTable(m_kcCodes.m_strVirtualKeyCodes, m_uiKey);

    // keybinder current key
    FGUI::DIMENSION dmStatusTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strStatus);
    FGUI::RENDER.Text(arWidgetRegion.m_iLeft + 10, arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (dmStatusTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strStatus);
  }

  void CKeyBinder::Update()
  {
    if (m_bIsGettingKey)
    {
      for (std::size_t key = 0; key < 256; key++)
      {
        // if the user has pressed a valid key
        if (FGUI::INPUT.IsKeyPressed(key))
        {
          // if the user press ESCAPE
          if (key == KEY_ESCAPE)
          {
            // change the key to an invalid key
            m_uiKey = 0;

            // reset status
            m_strStatus = "None";

            // block keybinder
            m_bIsGettingKey = false;
          }
          else // iterate the rest of the keys
          {
            m_strStatus = FGUI::KeyFromTable(m_kcCodes.m_strVirtualKeyCodes, static_cast<unsigned int>(key));

            // set key
            m_uiKey = key;

            // block keybinder from receiving input
            m_bIsGettingKey = false;
          }
        }
      }
    }
    
    // stop receiving input if another widget is being focused
    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget())
      {
        m_bIsGettingKey = false;
      }
    }
  }

  void CKeyBinder::Input()
  {
    m_bIsGettingKey = !m_bIsGettingKey;
  }

  void CKeyBinder::Save(nlohmann::json& module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName] = m_uiKey;
  }

  void CKeyBinder::Load(nlohmann::json& module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    // change widget default key to the one stored on file
    if (module.contains(strFormatedWidgetName))
    {
      m_uiKey = module[strFormatedWidgetName];
      m_strStatus = FGUI::KeyFromTable(m_kcCodes.m_strVirtualKeyCodes, m_uiKey);
      if (m_strStatus.empty())
      {
        m_strStatus = "None";
      }
    }
  }

  void CKeyBinder::Tooltip()
  {
    if (m_strTooltip.length() > 1 && !m_bIsGettingKey)
    {
      FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);

      FGUI::AREA arTooltipRegion = { (FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10) };

      FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
      FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
        arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
    }
  }

} // namespace FGUI