//
// FGUI - feature rich graphical user interface
//

// library includes
#include "combobox.hpp"
#include "container.hpp"

#include <algorithm>
#include <cstdlib>

namespace FGUI
{
  CComboBox::CComboBox()
  {
    m_strTitle = "ComboBox";
    m_anyFont = 0;
    m_dmSize = {150, 20};
    m_iCustomHeight = {m_dmSize.m_iHeight};
    m_iEntrySpacing = 20;
    m_ullSelectedEntry = 0;
    m_bIsOpened = false;
    m_prgpEntries = {};
    m_fnctCallback = nullptr;
    m_strTooltip = "";
    SetAnimationSupport(ANIMATION::FADE | ANIMATION::SCROLL);
    SetAnimationType(ANIMATION::FADE | ANIMATION::SCROLL);
    m_nType = static_cast<int>(WIDGET_TYPE::COMBOBOX);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::FOCUSABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CComboBox::SetState(bool onoff)
  {
    m_bIsOpened = onoff;
  }

  bool CComboBox::GetState()
  {
    return m_bIsOpened;
  }

  void CComboBox::SetIndex(std::size_t index)
  {
    m_ullSelectedEntry = index;
  }

  std::size_t CComboBox::GetIndex()
  {
    return m_ullSelectedEntry;
  }

  void CComboBox::SetValue(std::size_t index, unsigned int value)
  {
    if (index >= m_prgpEntries.second.size())
    {
      return;
    }

    m_prgpEntries.second[index] = value;
  }

  std::size_t CComboBox::GetValue()
  {
    if (m_ullSelectedEntry >= m_prgpEntries.second.size())
    {
      return 0;
    }

    return m_prgpEntries.second[m_ullSelectedEntry];
  }

  void CComboBox::AddEntry(std::string name, unsigned int value)
  {
    m_prgpEntries.first.emplace_back(name);
    m_prgpEntries.second.emplace_back(value);
  }

  void CComboBox::AddCallback(std::function<void()> callback)
  {
    m_fnctCallback = callback;
  }

  void CComboBox::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_iCustomHeight};

    m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, status == FGUI::WIDGET_STATUS::HOVERED || m_bIsOpened);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, m_anyFont, FGUI::STYLE.Text(), m_strTitle);

    const std::string strSelectedEntry = m_ullSelectedEntry < m_prgpEntries.first.size() ? m_prgpEntries.first[m_ullSelectedEntry] : std::string();
    FGUI::DIMENSION dmEntryTextSize = FGUI::RENDER.GetTextSize(m_anyFont, strSelectedEntry);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft + 10, arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (dmEntryTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), strSelectedEntry);

    if (m_bIsOpened)
    {
      constexpr int kMaxRows = 10;
      constexpr int kCue = 26;
      const int iCount = static_cast<int>(m_prgpEntries.first.size());
      const int iVisible = iCount > kMaxRows ? kMaxRows : iCount;
      const float flMaxScroll = static_cast<float>(std::max(0, iCount - iVisible) * m_iEntrySpacing);
      const float flOffset = m_pScroll.Offset();
      const int iPanelTop = arWidgetRegion.m_iTop + 21;
      const int iPanelHeight = iVisible * m_iEntrySpacing;

      FGUI::STYLE.Panel(arWidgetRegion.m_iLeft, iPanelTop, arWidgetRegion.m_iRight, iPanelHeight, 8, false);
      FGUI::RENDER.PushClip(arWidgetRegion.m_iLeft + 1, iPanelTop + 1, arWidgetRegion.m_iRight - 2, iPanelHeight - 2);

      for (int i = 0; i < iCount; i++)
      {
        const int iRowY = iPanelTop + static_cast<int>(static_cast<float>(i * m_iEntrySpacing) - flOffset);

        if (iRowY + m_iEntrySpacing <= iPanelTop || iRowY >= iPanelTop + iPanelHeight)
        {
          continue;
        }

        FGUI::AREA arEntryRegion = {arWidgetRegion.m_iLeft, iRowY, arWidgetRegion.m_iRight, m_iEntrySpacing};
        const bool bAtTop = std::abs(iRowY - iPanelTop) <= 2;
        const bool bAtBottom = std::abs((iRowY + m_iEntrySpacing) - (iPanelTop + iPanelHeight)) <= 2;
        const int iEdge = (bAtTop && bAtBottom) ? 3 : bAtTop ? 1 : bAtBottom ? 2 : 0;
        const bool bHot = FGUI::INPUT.IsCursorInArea(arEntryRegion);

        if (bHot || m_ullSelectedEntry == static_cast<std::size_t>(i))
        {
          FGUI::STYLE.Selection(arEntryRegion.m_iLeft + 1, arEntryRegion.m_iTop, arEntryRegion.m_iRight - 2, arEntryRegion.m_iBottom, bHot, iEdge);
          FGUI::RENDER.Text(arEntryRegion.m_iLeft + 8, arEntryRegion.m_iTop + 2, m_anyFont, {255, 255, 255}, m_prgpEntries.first[i]);
        }
        else
        {
          if (!bAtBottom)
          {
            FGUI::RENDER.Rectangle(arEntryRegion.m_iLeft + 1, (arEntryRegion.m_iTop + arEntryRegion.m_iBottom) - 1, arEntryRegion.m_iRight - 2, 1, FGUI::STYLE.Hairline());
          }

          FGUI::RENDER.Text(arEntryRegion.m_iLeft + 8, arEntryRegion.m_iTop + 2, m_anyFont, FGUI::STYLE.Text(), m_prgpEntries.first[i]);
        }
      }

      FGUI::RENDER.PopClip();

      const float flTopFade = m_pFadeTop.Value();
      const float flBottomFade = m_pFadeBottom.Value();
      FGUI::STYLE.ScrollCue(arWidgetRegion.m_iLeft, iPanelTop, arWidgetRegion.m_iRight, kCue, false, false, flTopFade);
      FGUI::STYLE.ScrollCue(arWidgetRegion.m_iLeft, iPanelTop + iPanelHeight - kCue, arWidgetRegion.m_iRight, kCue, true, false, flBottomFade);
    }

    // combobox dropdown arrow body
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 8, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 1, 8, 1, FGUI::STYLE.SoftAccent());
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 7, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 2, 6, 1, FGUI::STYLE.SoftAccent());
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 6, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 3, 4, 1, FGUI::STYLE.SoftAccent());
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 5, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 4, 2, 1, FGUI::STYLE.SoftAccent());
  }

  void CComboBox::Update()
  {
    constexpr int kMaxRows = 10;
    constexpr int kCue = 26;
    const int iCount = static_cast<int>(m_prgpEntries.first.size());
    const int iVisible = iCount > kMaxRows ? kMaxRows : iCount;
    const float flMaxScroll = static_cast<float>(std::max(0, iCount - iVisible) * m_iEntrySpacing);

    if (m_bIsOpened)
    {
      if (const auto pContainer = GetParentContainer())
      {
        pContainer->SetFocusedWidget(shared_from_this());
      }

      m_dmSize.m_iHeight = m_iEntrySpacing + (iVisible * m_iEntrySpacing) + 1;

      FGUI::AREA arPanel = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY + 21, m_dmSize.m_iWidth, iVisible * m_iEntrySpacing};

      if (FGUI::INPUT.IsCursorInArea(arPanel) && flMaxScroll > 0.f)
      {
        const int iWheel = FGUI::INPUT.ConsumeWheel();

        if (iWheel != 0)
        {
          m_pScroll.Nudge(static_cast<float>(-iWheel * m_iEntrySpacing), flMaxScroll);
        }

        const bool bShowTop = m_pScroll.Target() > 1.f;
        const bool bShowBottom = m_pScroll.Target() < flMaxScroll - 1.f;
        FGUI::AREA arTop = {arPanel.m_iLeft, arPanel.m_iTop, arPanel.m_iRight, kCue};
        FGUI::AREA arBottom = {arPanel.m_iLeft, arPanel.m_iTop + arPanel.m_iBottom - kCue, arPanel.m_iRight, kCue};
        const bool bOnTop = bShowTop && FGUI::INPUT.IsCursorInArea(arTop);
        const bool bOnBottom = bShowBottom && FGUI::INPUT.IsCursorInArea(arBottom);

        if (bOnTop || bOnBottom)
        {
          if (const auto pContainer = GetParentContainer())
          {
            pContainer->SetCursor(CURSOR_STYLE::HAND);
          }

          const int iSteps = m_pHold.Steps(FGUI::INPUT.IsKeyPressed(MOUSE_1), FGUI::INPUT.IsKeyHeld(MOUSE_1));

          if (iSteps != 0)
          {
            m_pScroll.Nudge(static_cast<float>((bOnBottom ? iSteps : -iSteps) * m_iEntrySpacing), flMaxScroll);
          }
        }
      }
    }
    else
    {
      m_dmSize.m_iHeight = m_iCustomHeight;
      m_pScroll.Snap(0.f, 0.f);
    }

    m_pScroll.Update(UsesAnimation(ANIMATION::SCROLL));

    const float flTop = m_bIsOpened && flMaxScroll > 0.f ? std::min(m_pScroll.Offset() / static_cast<float>(m_iEntrySpacing), 1.f) : 0.f;
    const float flBottom = m_bIsOpened && flMaxScroll > 0.f ? std::min((flMaxScroll - m_pScroll.Offset()) / static_cast<float>(m_iEntrySpacing), 1.f) : 0.f;
    const bool bFade = UsesAnimation(ANIMATION::FADE);
    m_pFadeTop.Toward(flTop, bFade);
    m_pFadeBottom.Toward(flBottom, bFade);

    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget() != shared_from_this())
      {
        m_bIsOpened = false;
      }
    }
  }

  void CComboBox::Input()
  {
    constexpr int kMaxRows = 10;
    constexpr int kCue = 26;
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_iCustomHeight};

    if (FGUI::INPUT.IsCursorInArea(arWidgetRegion))
    {
      m_bIsOpened = !m_bIsOpened;
    }

    if (!m_bIsOpened || FGUI::INPUT.IsCursorInArea(arWidgetRegion))
    {
      return;
    }

    const int iCount = static_cast<int>(m_prgpEntries.first.size());
    const int iVisible = iCount > kMaxRows ? kMaxRows : iCount;
    const int iPanelTop = GetAbsolutePosition().m_iY + 21;
    const int iPanelHeight = iVisible * m_iEntrySpacing;
    const float flOffset = m_pScroll.Offset();
    const float flMaxScroll = static_cast<float>(std::max(0, iCount - iVisible) * m_iEntrySpacing);
    FGUI::AREA arTop = {GetAbsolutePosition().m_iX, iPanelTop, m_dmSize.m_iWidth, kCue};
    FGUI::AREA arBottom = {GetAbsolutePosition().m_iX, iPanelTop + iPanelHeight - kCue, m_dmSize.m_iWidth, kCue};

    if ((m_pScroll.Target() > 1.f && FGUI::INPUT.IsCursorInArea(arTop)) || (m_pScroll.Target() < flMaxScroll - 1.f && FGUI::INPUT.IsCursorInArea(arBottom)))
    {
      return;
    }

    for (int i = 0; i < iCount; i++)
    {
      const int iRowY = iPanelTop + static_cast<int>(static_cast<float>(i * m_iEntrySpacing) - flOffset);

      if (iRowY + m_iEntrySpacing <= iPanelTop || iRowY >= iPanelTop + iPanelHeight)
      {
        continue;
      }

      FGUI::AREA arEntryRegion = {GetAbsolutePosition().m_iX, iRowY, m_dmSize.m_iWidth, m_iEntrySpacing};

      if (!FGUI::INPUT.IsCursorInArea(arEntryRegion))
      {
        continue;
      }

      m_ullSelectedEntry = static_cast<std::size_t>(i);

      if (m_fnctCallback)
      {
        m_fnctCallback();
      }

      m_bIsOpened = false;
      break;
    }
  }

  void CComboBox::Save(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName] = m_ullSelectedEntry;
  }

  void CComboBox::Load(nlohmann::json &module)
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

  void CComboBox::Tooltip()
  {
    if (m_strTooltip.length() > 1 && !m_bIsOpened)
    {
      FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);

      FGUI::AREA arTooltipRegion = {(FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10)};

      FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
      FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
                        arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
    }
  }

} // namespace FGUI