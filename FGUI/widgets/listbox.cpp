//
// FGUI - feature rich graphical user interface
//

// library includes
#include "listbox.hpp"
#include "container.hpp"

#include <algorithm>
#include <cstdlib>

namespace FGUI
{

  CListBox::CListBox()
  {
    m_strTitle = "ListBox";
    m_anyFont = 0;
    m_iEntrySpacing = 20;
    m_dmSize = {250, 300};
    m_ullSelectedEntry = 0;
    m_iScrollThumbPosition = 0;
    m_iThumbGrab = 0;
    m_fnctCallback = nullptr;
    m_bIsDraggingThumb = false;
    m_prgpEntries = {};
    m_strTooltip = "";
    SetAnimationSupport(ANIMATION::SCROLL);
    SetAnimationType(ANIMATION::SCROLL);
    m_nType = static_cast<int>(WIDGET_TYPE::LISTBOX);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CListBox::SetIndex(std::size_t index)
  {
    m_ullSelectedEntry = index;
  }

  std::size_t CListBox::GetIndex()
  {
    return m_ullSelectedEntry;
  }

  int CListBox::GetValue()
  {
    if (m_ullSelectedEntry >= m_prgpEntries.second.size())
    {
      return 0;
    }

    return m_prgpEntries.second[m_ullSelectedEntry];
  }

  void CListBox::AddEntry(std::string name, unsigned int value)
  {
    m_prgpEntries.first.emplace_back(name);
    m_prgpEntries.second.emplace_back(value);
  }

  void CListBox::AddCallback(std::function<void()> callback)
  {
    m_fnctCallback = callback;
  }

  namespace
  {
    int ClampScroll(int scroll, int maxScroll)
    {
      if (scroll < 0)
      {
        return 0;
      }

      if (scroll > maxScroll)
      {
        return maxScroll;
      }

      return scroll;
    }
  }

  void CListBox::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = { GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight };

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

    const int iVisible = m_iEntrySpacing > 0 ? m_dmSize.m_iHeight / m_iEntrySpacing : 0;
    const int iCount = static_cast<int>(m_prgpEntries.first.size());
    const int iMaxScroll = iCount > iVisible ? iCount - iVisible : 0;
    const bool bOverflow = iMaxScroll > 0;
    m_iScrollThumbPosition = ClampScroll(m_iScrollThumbPosition, iMaxScroll);

    const int iRowWidth = bOverflow ? m_dmSize.m_iWidth - 16 : m_dmSize.m_iWidth;
    const int iShown = iCount - m_iScrollThumbPosition < iVisible ? iCount - m_iScrollThumbPosition : iVisible;

    FGUI::STYLE.Panel(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, m_dmSize.m_iWidth, m_dmSize.m_iHeight, 8, false);

    // listbox label
    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, m_anyFont, FGUI::STYLE.Text(), m_strTitle);

    const float flOffset = m_pScroll.Offset();
    FGUI::RENDER.PushClip(arWidgetRegion.m_iLeft + 1, arWidgetRegion.m_iTop + 1, m_dmSize.m_iWidth - 2, m_dmSize.m_iHeight - 2);

    for (int iEntry = 0; iEntry < iCount; iEntry++)
    {
      const int iRowY = arWidgetRegion.m_iTop + static_cast<int>(static_cast<float>(iEntry * m_iEntrySpacing) - flOffset);

      if (iRowY + m_iEntrySpacing <= arWidgetRegion.m_iTop || iRowY >= arWidgetRegion.m_iTop + m_dmSize.m_iHeight)
      {
        continue;
      }

      const std::size_t i = static_cast<std::size_t>(iEntry);
      FGUI::AREA arEntryRegion = { arWidgetRegion.m_iLeft, iRowY, iRowWidth, m_iEntrySpacing };
      const bool bFirst = std::abs(iRowY - arWidgetRegion.m_iTop) <= 2;
      const bool bLast = std::abs((iRowY + m_iEntrySpacing) - (arWidgetRegion.m_iTop + m_dmSize.m_iHeight)) <= 2;
      int iEdge = (bFirst && bLast) ? 3 : bFirst ? 1 : bLast ? 2 : 0;

      if (bOverflow)
      {
        iEdge = (bFirst && bLast) ? 6 : bFirst ? 4 : bLast ? 5 : iEdge;
      }

      const bool bHot = FGUI::INPUT.IsCursorInArea(arEntryRegion);

      if (bHot && m_ullSelectedEntry != i)
      {
        FGUI::RENDER.Rectangle(arEntryRegion.m_iLeft + 1, arEntryRegion.m_iTop, arEntryRegion.m_iRight - 2, arEntryRegion.m_iBottom, FGUI::STYLE.SurfaceRaised());
      }
      else if (m_ullSelectedEntry != i && !bLast)
      {
        FGUI::RENDER.Rectangle(arEntryRegion.m_iLeft + 1, (arEntryRegion.m_iTop + arEntryRegion.m_iBottom) - 1, arEntryRegion.m_iRight - 2, 1, FGUI::STYLE.Hairline());
      }

      if (m_ullSelectedEntry == i)
      {
        FGUI::STYLE.Selection(arEntryRegion.m_iLeft + 1, arEntryRegion.m_iTop, arEntryRegion.m_iRight - 2, arEntryRegion.m_iBottom, bHot, iEdge);
      }

      FGUI::RENDER.Text((arEntryRegion.m_iLeft + 8), (arEntryRegion.m_iTop + 3), m_anyFont, FGUI::STYLE.Text(), m_prgpEntries.first[i]);
    }

    FGUI::RENDER.PopClip();

    if (bOverflow)
    {
      const int iTrackX = (arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) - 12;
      const int iTrackY = arWidgetRegion.m_iTop + 6;
      const int iTrackW = 8;
      const int iTrackH = m_dmSize.m_iHeight - 12;
      int iThumbH = iCount > 0 ? iTrackH * iVisible / iCount : iTrackH;

      if (iThumbH < 24)
      {
        iThumbH = 24;
      }

      if (iThumbH > iTrackH)
      {
        iThumbH = iTrackH;
      }

      const int iTravel = iTrackH - iThumbH;
      const int iThumbY = iTrackY + (iMaxScroll > 0 ? iTravel * m_iScrollThumbPosition / iMaxScroll : 0);
      FGUI::AREA arThumb = {iTrackX + 1, iThumbY, iTrackW - 2, iThumbH};
      FGUI::RENDER.Rectangle(iTrackX, iTrackY, iTrackW, iTrackH, FGUI::STYLE.Track());
      FGUI::RENDER.Outline(iTrackX, iTrackY, iTrackW, iTrackH, FGUI::STYLE.Border());
      const FGUI::COLOR clrHi = FGUI::STYLE.Accent();
      const FGUI::COLOR clrLo = {static_cast<std::uint8_t>(clrHi.m_ucRed * 0.55f), static_cast<std::uint8_t>(clrHi.m_ucGreen * 0.55f), static_cast<std::uint8_t>(clrHi.m_ucBlue * 0.55f), clrHi.m_ucAlpha};
      FGUI::RENDER.Gradient(arThumb.m_iLeft, arThumb.m_iTop, arThumb.m_iRight, arThumb.m_iBottom, clrHi, clrLo, false);
      FGUI::RENDER.Outline(arThumb.m_iLeft, arThumb.m_iTop, arThumb.m_iRight, arThumb.m_iBottom, FGUI::STYLE.Hairline());
    }

    IGNORE_ARGS(status);
  }

  void CListBox::Update()
  {
    const bool bWasDragging = m_bIsDraggingThumb;
    const int iVisible = m_iEntrySpacing > 0 ? m_dmSize.m_iHeight / m_iEntrySpacing : 0;
    const int iCount = static_cast<int>(m_prgpEntries.first.size());
    const int iMaxScroll = iCount > iVisible ? iCount - iVisible : 0;
    FGUI::AREA arWidgetRegion = { GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight };

    if (iMaxScroll <= 0)
    {
      m_iScrollThumbPosition = 0;
      m_bIsDraggingThumb = false;
    }
    else if (m_bIsDraggingThumb)
    {
      if (FGUI::INPUT.IsKeyHeld(MOUSE_1))
      {
        const int iTrackY = arWidgetRegion.m_iTop + 6;
        const int iTrackH = m_dmSize.m_iHeight - 12;
        int iThumbH = iTrackH * iVisible / iCount;

        if (iThumbH < 24)
        {
          iThumbH = 24;
        }

        if (iThumbH > iTrackH)
        {
          iThumbH = iTrackH;
        }

        const int iTravel = iTrackH - iThumbH;
        const int iThumbY = FGUI::INPUT.GetCursorPos().m_iY - m_iThumbGrab;

        if (iTravel <= 0)
        {
          m_iScrollThumbPosition = 0;
        }
        else
        {
          const float flRatio = static_cast<float>(iThumbY - iTrackY) / static_cast<float>(iTravel);
          m_iScrollThumbPosition = static_cast<int>(flRatio * static_cast<float>(iMaxScroll) + 0.5f);
        }
      }
      else
      {
        m_bIsDraggingThumb = false;
      }
    }
    else if (FGUI::INPUT.IsCursorInArea(arWidgetRegion))
    {
        const int iWheel = FGUI::INPUT.ConsumeWheel();

      if (iWheel != 0)
      {
        m_iScrollThumbPosition -= iWheel;
      }
    }

    m_iScrollThumbPosition = ClampScroll(m_iScrollThumbPosition, iMaxScroll);
    const float flMaxScroll = static_cast<float>(iMaxScroll * m_iEntrySpacing);
    const float flTarget = static_cast<float>(m_iScrollThumbPosition * m_iEntrySpacing);

    if (m_bIsDraggingThumb)
    {
      m_pScroll.Follow(flTarget, flMaxScroll, UsesAnimation(ANIMATION::SCROLL));
    }
    else if (bWasDragging)
    {
      m_pScroll.Retarget(flTarget, flMaxScroll);
    }
    else
    {
      m_pScroll.SetTarget(flTarget, flMaxScroll);
    }

    m_pScroll.Update(UsesAnimation(ANIMATION::SCROLL));

    // stop scrolling if another widget is being focused
    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget())
      {
        m_bIsDraggingThumb = false;
      }
    }
  }

  void CListBox::Input()
  {
    FGUI::AREA arWidgetRegion = { GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight };
    const int iVisible = m_iEntrySpacing > 0 ? m_dmSize.m_iHeight / m_iEntrySpacing : 0;
    const int iCount = static_cast<int>(m_prgpEntries.first.size());
    const bool bOverflow = iCount > iVisible;

    if (bOverflow)
    {
      FGUI::AREA arScrollBarRegion = { (arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) - 16, arWidgetRegion.m_iTop, 16, m_dmSize.m_iHeight };

      if (FGUI::INPUT.IsCursorInArea(arScrollBarRegion))
      {
        const int iTrackY = arWidgetRegion.m_iTop + 6;
        const int iTrackH = m_dmSize.m_iHeight - 12;
        int iThumbH = iCount > 0 ? iTrackH * iVisible / iCount : iTrackH;

        if (iThumbH < 24)
        {
          iThumbH = 24;
        }

        if (iThumbH > iTrackH)
        {
          iThumbH = iTrackH;
        }

        const int iMaxScroll = iCount - iVisible;
        const int iTravel = iTrackH - iThumbH;
        const int iThumbY = iTrackY + (iMaxScroll > 0 ? iTravel * m_iScrollThumbPosition / iMaxScroll : 0);
        m_bIsDraggingThumb = true;
        m_iThumbGrab = FGUI::INPUT.GetCursorPos().m_iY - iThumbY;
        return;
      }
    }

    const int iRowWidth = bOverflow ? m_dmSize.m_iWidth - 16 : m_dmSize.m_iWidth;
    const int iShown = iCount - m_iScrollThumbPosition < iVisible ? iCount - m_iScrollThumbPosition : iVisible;

    for (int iShownIndex = 0; iShownIndex < iShown; iShownIndex++)
    {
      const std::size_t i = static_cast<std::size_t>(m_iScrollThumbPosition + iShownIndex);
      FGUI::AREA arEntryRegion = { arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop + (m_iEntrySpacing * iShownIndex), iRowWidth, m_iEntrySpacing };

      if (FGUI::INPUT.IsCursorInArea(arEntryRegion))
      {
        m_ullSelectedEntry = i;
      }

      if (m_ullSelectedEntry == i && m_fnctCallback)
      {
        m_fnctCallback();
      }
    }
  }

  void CListBox::Save(nlohmann::json& module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName] = m_ullSelectedEntry;
  }

  void CListBox::Load(nlohmann::json& module)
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

  void CListBox::Tooltip()
  {
    if (m_strTooltip.length() > 1)
    {
      FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);

      FGUI::AREA arTooltipRegion = { (FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10) };

      FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
      FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
        arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
    }
  }
} // namespace FGUI