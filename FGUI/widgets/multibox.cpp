//
// FGUI - feature rich graphical user interface
//

// library includes
#include "multibox.hpp"
#include "container.hpp"
#include "../internal/dropdown.hpp"

namespace FGUI
{

  CMultiBox::CMultiBox()
  {
    m_strTitle = "MultiBox";
    m_anyFont = 0;
    m_dmSize = {150, 20};
    m_iCustomHeight = {m_dmSize.m_iHeight};
    m_iEntrySpacing = 20;
    m_prgpEntries = {};
    m_bIsOpened = false;
    m_strTooltip = "";
    SetAnimationSupport(ANIMATION::FADE | ANIMATION::SCROLL);
    SetAnimationType(ANIMATION::FADE | ANIMATION::SCROLL);
    m_nType = static_cast<int>(WIDGET_TYPE::MULTIBOX);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::FOCUSABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CMultiBox::SetState(bool onoff)
  {
    m_bIsOpened = onoff;
  }

  bool CMultiBox::GetState()
  {
    return m_bIsOpened;
  }

  void CMultiBox::SetValue(std::size_t index, bool value)
  {
    if (index >= m_prgpEntries.second.size())
    {
      return;
    }

    m_prgpEntries.second[index] = value;
  }

  std::size_t CMultiBox::GetValue(std::size_t index)
  {
    if (index >= m_prgpEntries.second.size())
    {
      return 0;
    }

    return m_prgpEntries.second[index];
  }

  void CMultiBox::AddEntry(std::string name, bool value)
  {
    m_prgpEntries.first.emplace_back(name);
    m_prgpEntries.second.emplace_back(value);
  }

  void CMultiBox::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_iCustomHeight};

    const FGUI::FONT drawFont = GetAlternativeFont();

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(drawFont, m_strTitle);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, status == FGUI::WIDGET_STATUS::HOVERED || m_bIsOpened);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, drawFont, FGUI::STYLE.Text(), m_strTitle);

    // string format
    std::string strMultiString = {};

    for (std::size_t i = 0; i < m_prgpEntries.first.size(); ++i)
    {
      // switches
      bool bHasReachedLength = strMultiString.length() > 15;
      bool bIsFirstItem = strMultiString.length() == 0;

      if (m_prgpEntries.second[i] && !bHasReachedLength)
      {
        if (!m_prgpEntries.first[i].empty())
        {
          if (!bIsFirstItem)
          {
            strMultiString.append(", ");
          }

          strMultiString.append(m_prgpEntries.first[i]);
        }
      }
      else if (bHasReachedLength && !bIsFirstItem)
      {
        strMultiString.append(" ...");

        break;
      }
    }

    if (strMultiString.length() == 0)
    {
      strMultiString.assign("None");
    }

    FGUI::DIMENSION dmValueTextSize = FGUI::RENDER.GetTextSize(m_anyFont, strMultiString);
    FGUI::RENDER.Text(arWidgetRegion.m_iLeft + 10, arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (dmValueTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), strMultiString);

    if (m_bIsOpened)
    {
      const Dropdown::Metrics metrics = Dropdown::Measure(static_cast<int>(m_prgpEntries.first.size()), m_iEntrySpacing, arWidgetRegion.m_iTop);
      Dropdown::DrawRows(arWidgetRegion.m_iLeft, arWidgetRegion.m_iRight, m_iEntrySpacing, m_pScroll.Offset(), m_anyFont, m_prgpEntries.first, metrics, [&](int index, const FGUI::AREA &row) {
        return FGUI::INPUT.IsCursorInArea(row) || static_cast<bool>(m_prgpEntries.second[static_cast<std::size_t>(index)]);
      });
      Dropdown::DrawCues(arWidgetRegion.m_iLeft, arWidgetRegion.m_iRight, metrics, m_pFadeTop.Value(), m_pFadeBottom.Value());
    }

    // three bars, since this control picks several entries rather than one
    const int iIconX = (arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) - 20;
    const int iIconY = arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - 4;
    FGUI::RENDER.Rectangle(iIconX, iIconY, 10, 2, FGUI::STYLE.TextMuted());
    FGUI::RENDER.Rectangle(iIconX, iIconY + 3, 10, 2, FGUI::STYLE.TextMuted());
    FGUI::RENDER.Rectangle(iIconX, iIconY + 6, 10, 2, FGUI::STYLE.TextMuted());
  }

  void CMultiBox::Update()
  {
    Dropdown::Update(m_bIsOpened, m_dmSize, m_iCustomHeight, 2, m_iEntrySpacing, static_cast<int>(m_prgpEntries.first.size()), m_pScroll, m_pHold, m_pFadeTop, m_pFadeBottom, UsesAnimation(ANIMATION::FADE), UsesAnimation(ANIMATION::SCROLL), shared_from_this());

    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget() != shared_from_this())
      {
        m_bIsOpened = false;
      }
    }
  }

  bool CMultiBox::RetainsFocus() const
  {
    return m_bIsOpened;
  }

  bool CMultiBox::HasOpenDropdown() const
  {
    return m_bIsOpened;
  }

  void CMultiBox::OnFocusLost()
  {
    m_bIsOpened = false;
    m_dmSize.m_iHeight = m_iCustomHeight;
    m_pScroll.Snap(0.f, 0.f);
    InvalidateLayout();
  }

  void CMultiBox::Input()
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_iCustomHeight};

    if (FGUI::INPUT.IsKeyPressed(MOUSE_1) && FGUI::INPUT.IsCursorInArea(arWidgetRegion))
    {
      m_bIsOpened = !m_bIsOpened;
    }

    if (!m_bIsOpened || FGUI::INPUT.IsCursorInArea(arWidgetRegion))
    {
      return;
    }

    const Dropdown::Metrics metrics = Dropdown::Measure(static_cast<int>(m_prgpEntries.first.size()), m_iEntrySpacing, GetAbsolutePosition().m_iY);
    const int iHit = Dropdown::HitRow(GetAbsolutePosition().m_iX, m_dmSize.m_iWidth, m_iEntrySpacing, m_pScroll.Offset(), metrics);
    if (iHit >= 0)
    {
      const std::size_t index = static_cast<std::size_t>(iHit);
      m_prgpEntries.second[index] = !m_prgpEntries.second[index];
      if (m_prgpEntries.second[index])
      {
        m_bIsOpened = false;
      }
      return;
    }

    if (Dropdown::OnScrollCue(GetAbsolutePosition().m_iX, m_dmSize.m_iWidth, metrics, m_pScroll.Target()))
    {
      return;
    }
  }

  void CMultiBox::Save(nlohmann::json &module)
  {
    const std::string key = ConfigKey();
    for (std::size_t i = 0; i < m_prgpEntries.first.size(); i++)
    {
      module[key][ConfigKey(m_prgpEntries.first[i])] = static_cast<bool>(m_prgpEntries.second[i]);
    }
  }

  void CMultiBox::Load(nlohmann::json &module)
  {
    const std::string key = ConfigKey();
    if (!module.contains(key))
    {
      return;
    }

    for (std::size_t i = 0; i < m_prgpEntries.first.size(); i++)
    {
      const std::string entry = ConfigKey(m_prgpEntries.first[i]);
      if (module[key].contains(entry))
      {
        SetValue(i, module[key][entry]);
      }
    }
  }

  void CMultiBox::Tooltip()
  {
    if (!m_bIsOpened)
    {
      CWidgets::Tooltip();
    }
  }

} // namespace FGUI