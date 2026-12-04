//
// FGUI - feature rich graphical user interface
//

// library includes
#include "tabpanel.hpp"
#include "container.hpp"

#include <algorithm>

namespace FGUI
{

  CTabPanel::CTabPanel()
  {
    m_strTitle = "TabsPanel";
    m_anyFont = 0;
    m_ullSelectedEntry = 0;
    m_dmSize = { 110, 25 };
    m_prgpTabButtons = {};
    m_strTooltip = "";
    m_nStyle = static_cast<int>(TAB_STYLE::HORIZONTAL);
    SetAnimationSupport(ANIMATION::FADE | ANIMATION::SCROLL);
    SetAnimationType(ANIMATION::FADE | ANIMATION::SCROLL);
    m_nType = static_cast<int>(WIDGET_TYPE::TABPANEL);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE);
  }

  void CTabPanel::AddTab(std::string title)
  {
    m_prgpTabButtons.emplace_back(title);
  }

  void CTabPanel::SetIndex(std::size_t index)
  {
    m_ullSelectedEntry = index;
  }

  bool CTabPanel::Select(const std::string& title)
  {
    for (std::size_t i = 0; i < m_prgpTabButtons.size(); ++i)
    {
      if (m_prgpTabButtons[i] == title)
      {
        m_ullSelectedEntry = i;
        return true;
      }
    }

    return false;
  }

  std::size_t CTabPanel::GetIndex()
  {
    return m_ullSelectedEntry;
  }

  void CTabPanel::SetStyle(FGUI::TAB_STYLE style)
  {
    m_nStyle = static_cast<int>(style);
  }

  int CTabPanel::GetStyle()
  {
    return m_nStyle;
  }

  FGUI::AREA CTabPanel::TabBounds(std::size_t index)
  {
    const bool bHorizontal = m_nStyle == static_cast<int>(TAB_STYLE::HORIZONTAL);
    constexpr int iGap = 8;
    m_iEntrySpacing = (bHorizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight) + iGap;

    FGUI::POINT ptOrigin = GetAbsolutePosition();
    const auto pParent = GetParentWidget();
    const int iCount = m_prgpTabButtons.empty() ? 1 : static_cast<int>(m_prgpTabButtons.size());
    const int iSpan = bHorizontal ? (iCount * m_dmSize.m_iWidth) + ((iCount - 1) * iGap) : (iCount * m_dmSize.m_iHeight) + ((iCount - 1) * iGap);

    if (pParent)
    {
      const FGUI::POINT ptParent = pParent->GetAbsolutePosition();
      const int iRoom = bHorizontal ? pParent->GetSize().m_iWidth : pParent->GetSize().m_iHeight;
      const int iOverflow = iSpan - iRoom;

      if (bHorizontal)
      {
        ptOrigin.m_iX = iOverflow > 0 ? ptParent.m_iX - static_cast<int>(m_pScroll.Offset()) : ptParent.m_iX + (iRoom - iSpan) / 2;
      }
      else if (iOverflow > 0)
      {
        ptOrigin.m_iY = ptParent.m_iY - static_cast<int>(m_pScroll.Offset());
      }
      else
      {
        ptOrigin.m_iX = ptParent.m_iX + (pParent->GetSize().m_iWidth - m_dmSize.m_iWidth) / 2;
      }
    }

    if (bHorizontal)
    {
      return {ptOrigin.m_iX + (static_cast<int>(index) * m_iEntrySpacing), ptOrigin.m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
    }

    return {ptOrigin.m_iX, ptOrigin.m_iY + (static_cast<int>(index) * m_iEntrySpacing), m_dmSize.m_iWidth, m_dmSize.m_iHeight};
  }

  void CTabPanel::Geometry(FGUI::WIDGET_STATUS status)
  {
    if (m_prgpTabButtons.empty())
    {
      return;
    }

    m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);

    const bool bHorizontal = m_nStyle == static_cast<int>(TAB_STYLE::HORIZONTAL);
    const auto pParent = GetParentWidget();
    bool bClipped = false;
    float flMax = 0.f;

    if (pParent)
    {
      const int iCount = static_cast<int>(m_prgpTabButtons.size());
      constexpr int iGap = 8;
      const int iSpan = bHorizontal ? (iCount * m_dmSize.m_iWidth) + ((iCount - 1) * iGap) : (iCount * m_dmSize.m_iHeight) + ((iCount - 1) * iGap);
      const int iRoom = bHorizontal ? pParent->GetSize().m_iWidth : pParent->GetSize().m_iHeight;
      flMax = static_cast<float>(std::max(0, iSpan - iRoom));

      if (flMax > 0.f)
      {
        const FGUI::POINT ptParent = pParent->GetAbsolutePosition();
        FGUI::RENDER.PushClip(ptParent.m_iX, GetAbsolutePosition().m_iY, pParent->GetSize().m_iWidth, bHorizontal ? m_dmSize.m_iHeight : pParent->GetSize().m_iHeight);
        bClipped = true;
      }
    }

    for (std::size_t i = 0; i < m_prgpTabButtons.size(); i++)
    {
      const FGUI::AREA arTab = TabBounds(i);
      const bool bHot = FGUI::INPUT.IsCursorInArea(arTab);
      const bool bSelected = m_ullSelectedEntry == i;

      FGUI::STYLE.Button(arTab.m_iLeft, arTab.m_iTop, arTab.m_iRight, arTab.m_iBottom, bHot, bSelected);

      const FGUI::DIMENSION dmText = FGUI::RENDER.GetTextSize(m_anyFont, m_prgpTabButtons[i]);
      const int iTextX = arTab.m_iLeft + (arTab.m_iRight - dmText.m_iWidth) / 2;
      const int iTextY = arTab.m_iTop + (arTab.m_iBottom - dmText.m_iHeight) / 2;
      FGUI::RENDER.Text(iTextX, iTextY, m_anyFont, (bSelected || bHot) ? FGUI::STYLE.Text() : FGUI::STYLE.SoftAccent(), m_prgpTabButtons[i]);
    }

    if (bClipped)
    {
      FGUI::RENDER.PopClip();
    }

    if (pParent && flMax > 0.f)
    {
      constexpr int kCue = 26;
      const FGUI::POINT ptParent = pParent->GetAbsolutePosition();
      const float flStart = m_pFadeStart.Value();
      const float flEnd = m_pFadeEnd.Value();

      if (bHorizontal)
      {
        FGUI::STYLE.ScrollCue(ptParent.m_iX, GetAbsolutePosition().m_iY, kCue, m_dmSize.m_iHeight, false, true, flStart);
        FGUI::STYLE.ScrollCue(ptParent.m_iX + pParent->GetSize().m_iWidth - kCue, GetAbsolutePosition().m_iY, kCue, m_dmSize.m_iHeight, true, true, flEnd);
      }
      else
      {
        FGUI::STYLE.ScrollCue(GetAbsolutePosition().m_iX, ptParent.m_iY, m_dmSize.m_iWidth, kCue, false, false, flStart);
        FGUI::STYLE.ScrollCue(GetAbsolutePosition().m_iX, ptParent.m_iY + pParent->GetSize().m_iHeight - kCue, m_dmSize.m_iWidth, kCue, true, false, flEnd);
      }
    }

    IGNORE_ARGS(status);
  }

  void CTabPanel::Update()
  {
    const bool bHorizontal = m_nStyle == static_cast<int>(TAB_STYLE::HORIZONTAL);
    m_iEntrySpacing = (bHorizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight) + 8;
    const auto pParent = GetParentWidget();
    float flMax = 0.f;

    if (pParent && !m_prgpTabButtons.empty())
    {
      const int iCount = static_cast<int>(m_prgpTabButtons.size());
      constexpr int iGap = 8;
      const int iSpan = bHorizontal ? (iCount * m_dmSize.m_iWidth) + ((iCount - 1) * iGap) : (iCount * m_dmSize.m_iHeight) + ((iCount - 1) * iGap);
      const int iRoom = bHorizontal ? pParent->GetSize().m_iWidth : pParent->GetSize().m_iHeight;
      flMax = static_cast<float>(std::max(0, iSpan - iRoom));
    }

    if (flMax <= 0.f)
    {
      m_pScroll.Snap(0.f, 0.f);
    }
    else if (pParent)
    {
      const FGUI::POINT ptParent = pParent->GetAbsolutePosition();
      FGUI::AREA arStrip = bHorizontal ? FGUI::AREA{ptParent.m_iX, GetAbsolutePosition().m_iY, pParent->GetSize().m_iWidth, m_dmSize.m_iHeight} : FGUI::AREA{GetAbsolutePosition().m_iX, ptParent.m_iY, m_dmSize.m_iWidth, pParent->GetSize().m_iHeight};

      if (FGUI::INPUT.IsCursorInArea(arStrip))
      {
        const int iWheel = FGUI::INPUT.ConsumeWheel();

        if (iWheel != 0)
        {
          m_pScroll.Nudge(static_cast<float>(-iWheel * m_iEntrySpacing), flMax);
        }

        constexpr int kCue = 26;
        FGUI::AREA arStart = bHorizontal ? FGUI::AREA{ptParent.m_iX, arStrip.m_iTop, kCue, arStrip.m_iBottom} : FGUI::AREA{arStrip.m_iLeft, ptParent.m_iY, arStrip.m_iRight, kCue};
        FGUI::AREA arEnd = bHorizontal ? FGUI::AREA{ptParent.m_iX + pParent->GetSize().m_iWidth - kCue, arStrip.m_iTop, kCue, arStrip.m_iBottom} : FGUI::AREA{arStrip.m_iLeft, ptParent.m_iY + pParent->GetSize().m_iHeight - kCue, arStrip.m_iRight, kCue};
        const bool bStart = m_pScroll.Target() > 1.f && FGUI::INPUT.IsCursorInArea(arStart);
        const bool bEnd = m_pScroll.Target() < flMax - 1.f && FGUI::INPUT.IsCursorInArea(arEnd);

        if (bStart || bEnd)
        {
          if (const auto pContainer = GetParentContainer())
          {
            pContainer->SetCursor(CURSOR_STYLE::HAND);
          }

          const int iSteps = m_pHold.Steps(FGUI::INPUT.IsKeyPressed(MOUSE_1), FGUI::INPUT.IsKeyHeld(MOUSE_1));

          if (iSteps != 0)
          {
            m_pScroll.Nudge(static_cast<float>((bEnd ? iSteps : -iSteps) * m_iEntrySpacing), flMax);
          }

          m_pScroll.Update(UsesAnimation(ANIMATION::SCROLL));
          const float flStart = flMax > 0.f ? std::min(m_pScroll.Offset() / static_cast<float>(m_iEntrySpacing), 1.f) : 0.f;
          const float flEnd = flMax > 0.f ? std::min((flMax - m_pScroll.Offset()) / static_cast<float>(m_iEntrySpacing), 1.f) : 0.f;
          const bool bFade = UsesAnimation(ANIMATION::FADE);
          m_pFadeStart.Toward(flStart, bFade);
          m_pFadeEnd.Toward(flEnd, bFade);
          return;
        }
      }
    }

    m_pScroll.Update(UsesAnimation(ANIMATION::SCROLL));
    {
      const float flStart = flMax > 0.f ? std::min(m_pScroll.Offset() / static_cast<float>(m_iEntrySpacing), 1.f) : 0.f;
      const float flEnd = flMax > 0.f ? std::min((flMax - m_pScroll.Offset()) / static_cast<float>(m_iEntrySpacing), 1.f) : 0.f;
      const bool bFade = UsesAnimation(ANIMATION::FADE);
      m_pFadeStart.Toward(flStart, bFade);
      m_pFadeEnd.Toward(flEnd, bFade);
    }

    for (std::size_t i = 0; i < m_prgpTabButtons.size(); i++)
    {
      if (!FGUI::INPUT.IsCursorInArea(TabBounds(i)))
      {
        continue;
      }

      if (FGUI::INPUT.IsKeyPressed(MOUSE_1))
      {
        m_ullSelectedEntry = i;

        if (m_ullSelectedEntry != i)
        {
          if (const auto pContainer = GetParentContainer())
          {
            pContainer->SetFocusedWidget(nullptr);
          }
        }
      }
    }
  }

  void CTabPanel::Input()
  {
  }

  void CTabPanel::Save(nlohmann::json& module)
  {
    IGNORE_ARGS(module);
  }

  void CTabPanel::Load(nlohmann::json& module)
  {
    IGNORE_ARGS(module);
  }

  void CTabPanel::Tooltip()
  {
  }

} // namespace FGUI