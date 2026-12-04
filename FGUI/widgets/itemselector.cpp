//
// FGUI - feature rich graphical user interface
//

// library includes
#include "itemselector.hpp"

namespace FGUI
{
  CItemSelector::CItemSelector()
  {
    m_strTitle = "ItemSelector";
    m_anyFont = 0;
    m_dmSize = {150, 20};
    m_ullSelectedEntry = 0;
    m_prgpEntries = {};
    m_strTooltip = "";
    SetAnimationSupport(ANIMATION::SLIDE);
    SetAnimationType(ANIMATION::SLIDE);
    m_nType = static_cast<int>(WIDGET_TYPE::ITEMSELECTOR);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CItemSelector::SetIndex(std::size_t index)
  {
    m_ullSelectedEntry = index;
  }

  std::size_t CItemSelector::GetIndex()
  {
    return m_ullSelectedEntry;
  }

  void CItemSelector::SetValue(std::size_t index, unsigned int value)
  {
    if (index >= m_prgpEntries.second.size())
    {
      return;
    }

    m_prgpEntries.second[index] = value;
  }

  std::size_t CItemSelector::GetValue()
  {
    if (m_ullSelectedEntry >= m_prgpEntries.second.size())
    {
      return 0;
    }

    return m_prgpEntries.second[m_ullSelectedEntry];
  }

  void CItemSelector::AddEntry(std::string name, unsigned int value)
  {
    m_prgpEntries.first.emplace_back(name);
    m_prgpEntries.second.emplace_back(value);
  }

  void CItemSelector::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arLeftButtonRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, 20, m_dmSize.m_iHeight};
    FGUI::AREA arWidgetRegion = {(arLeftButtonRegion.m_iLeft + arLeftButtonRegion.m_iRight), arLeftButtonRegion.m_iTop, (m_dmSize.m_iWidth - (arLeftButtonRegion.m_iRight * 2)), m_dmSize.m_iHeight};
    FGUI::AREA arRightButtonRegion = {(arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight), arWidgetRegion.m_iTop, 20, m_dmSize.m_iHeight};

    m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);

    const std::string strSelectedEntry = m_ullSelectedEntry < m_prgpEntries.first.size() ? m_prgpEntries.first[m_ullSelectedEntry] : std::string();

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

    const bool bLeftHot = FGUI::INPUT.IsCursorInArea(arLeftButtonRegion);
    const bool bRightHot = FGUI::INPUT.IsCursorInArea(arRightButtonRegion);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, false);
    FGUI::STYLE.Button(arLeftButtonRegion.m_iLeft, arLeftButtonRegion.m_iTop, arLeftButtonRegion.m_iRight, arLeftButtonRegion.m_iBottom, bLeftHot);
    FGUI::STYLE.Button(arRightButtonRegion.m_iLeft, arRightButtonRegion.m_iTop, arRightButtonRegion.m_iRight, arRightButtonRegion.m_iBottom, bRightHot);

    const auto DrawChevron = [](int x, int y, bool bLeft, FGUI::COLOR clrArrow)
    {
      if (bLeft)
      {
        FGUI::RENDER.Rectangle(x, y + 3, 1, 2, clrArrow);
        FGUI::RENDER.Rectangle(x + 1, y + 2, 1, 4, clrArrow);
        FGUI::RENDER.Rectangle(x + 2, y + 1, 1, 6, clrArrow);
        FGUI::RENDER.Rectangle(x + 3, y, 1, 8, clrArrow);
      }
      else
      {
        FGUI::RENDER.Rectangle(x, y, 1, 8, clrArrow);
        FGUI::RENDER.Rectangle(x + 1, y + 1, 1, 6, clrArrow);
        FGUI::RENDER.Rectangle(x + 2, y + 2, 1, 4, clrArrow);
        FGUI::RENDER.Rectangle(x + 3, y + 3, 1, 2, clrArrow);
      }
    };

    const int iLeftArrowX = arLeftButtonRegion.m_iLeft + (arLeftButtonRegion.m_iRight - 4) / 2;
    const int iRightArrowX = arRightButtonRegion.m_iLeft + (arRightButtonRegion.m_iRight - 4) / 2;
    const int iArrowY = arLeftButtonRegion.m_iTop + (arLeftButtonRegion.m_iBottom - 8) / 2;
    DrawChevron(iLeftArrowX, iArrowY, true, bLeftHot ? FGUI::STYLE.Text() : FGUI::STYLE.SoftAccent());
    DrawChevron(iRightArrowX, iArrowY, false, bRightHot ? FGUI::STYLE.Text() : FGUI::STYLE.SoftAccent());

    // item selector label
    FGUI::RENDER.Text(arLeftButtonRegion.m_iLeft, (arLeftButtonRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, m_anyFont, FGUI::STYLE.Text(), m_strTitle);

    const int iCount = static_cast<int>(m_prgpEntries.first.size());
    const int iSlot = arWidgetRegion.m_iRight;
    const float flOffset = m_pScroll.Offset();
    const int iTextY = arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (FGUI::RENDER.GetTextSize(m_anyFont, strSelectedEntry).m_iHeight / 2);

    FGUI::RENDER.PushClip(arWidgetRegion.m_iLeft + 4, arWidgetRegion.m_iTop + 1, arWidgetRegion.m_iRight - 8, arWidgetRegion.m_iBottom - 2);

    for (int iEntry = 0; iEntry < iCount; ++iEntry)
    {
      const int iX = arWidgetRegion.m_iLeft + static_cast<int>(static_cast<float>(iEntry * iSlot) - flOffset);

      if (iX + iSlot <= arWidgetRegion.m_iLeft || iX >= arWidgetRegion.m_iLeft + iSlot)
      {
        continue;
      }

      FGUI::DIMENSION dmEntrySize = FGUI::RENDER.GetTextSize(m_anyFont, m_prgpEntries.first[static_cast<std::size_t>(iEntry)]);
      FGUI::RENDER.Text(iX + (iSlot / 2) - (dmEntrySize.m_iWidth / 2), iTextY, m_anyFont, FGUI::STYLE.Text(), m_prgpEntries.first[static_cast<std::size_t>(iEntry)]);
    }

    FGUI::RENDER.PopClip();

    IGNORE_ARGS(status);
  }

  void CItemSelector::Update()
  {
    const int iSlot = m_dmSize.m_iWidth - 40;
    const int iCount = static_cast<int>(m_prgpEntries.first.size());

    if (iCount <= 0 || iSlot <= 0)
    {
      m_pScroll.Snap(0.f, 0.f);
      return;
    }

    if (m_ullSelectedEntry >= m_prgpEntries.first.size())
    {
      m_ullSelectedEntry = 0;
    }

    const float flMax = static_cast<float>((iCount - 1) * iSlot);
    m_pScroll.SetTarget(static_cast<float>(m_ullSelectedEntry) * static_cast<float>(iSlot), flMax);
    m_pScroll.Update(UsesAnimation(ANIMATION::SLIDE));
  }

  void CItemSelector::Input()
  {
    if (m_prgpEntries.first.empty())
    {
      return;
    }

    if (m_ullSelectedEntry >= m_prgpEntries.first.size())
    {
      m_ullSelectedEntry = 0;
    }
    FGUI::AREA arLeftButtonRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, 20, m_dmSize.m_iHeight};
    FGUI::AREA arWidgetRegion = {(arLeftButtonRegion.m_iLeft + arLeftButtonRegion.m_iRight), arLeftButtonRegion.m_iTop, (m_dmSize.m_iWidth - (arLeftButtonRegion.m_iRight * 2)), m_dmSize.m_iHeight};
    FGUI::AREA arRightButtonRegion = {(arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight), arWidgetRegion.m_iTop, 20, m_dmSize.m_iHeight};

    if (FGUI::INPUT.IsCursorInArea(arLeftButtonRegion))
    {
      if (m_ullSelectedEntry > 0)
      {
        m_ullSelectedEntry--;
      }
    }
    else if (FGUI::INPUT.IsCursorInArea(arRightButtonRegion))
    {
      if (m_ullSelectedEntry < (m_prgpEntries.first.size() - 1))
      {
        m_ullSelectedEntry++;
      }
    }
  }

  void CItemSelector::Save(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName] = m_ullSelectedEntry;
  }

  void CItemSelector::Load(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    // change widget selected entry to the one stored on file
    if (module.contains(strFormatedWidgetName))
    {
      m_ullSelectedEntry = module[strFormatedWidgetName];
    }
  }

  void CItemSelector::Tooltip()
  {
    if (m_strTooltip.length() > 1 && m_ullSelectedEntry == 0)
    {
      FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);

      FGUI::AREA arTooltipRegion = {(FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10)};

      FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
      FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
                        arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
    }
  }

} // namespace FGUI