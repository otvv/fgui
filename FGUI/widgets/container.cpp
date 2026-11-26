//
// FGUI - feature rich graphical user interface
//

// library includes
#include "container.hpp"
#include "checkbox.hpp"
#include "label.hpp"
#include "tabpanel.hpp"

#include <algorithm>
#include <cmath>

namespace FGUI
{
  CContainer::CContainer()
  {
    m_strTitle = "";
    m_strTooltip = "";
    m_bScrollBarState = false;
    m_bIsOpened = false;
    m_uiKey = 0;
    m_anyFont = 0;
    m_iWidgetScrollOffset = 0;
    m_iWidgetScrollOffsetX = 0;
    m_fnctCallback = nullptr;
    m_bIsFocusingOnWidget = false;
    m_pParentWidget = nullptr;
    m_pFocusedWidget = nullptr;
    m_nCursorStyle = static_cast<int>(CURSOR_STYLE::ARROW);
    m_nType = static_cast<int>(WIDGET_TYPE::CONTAINER);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::DRAW_FIRST);
  }

  void CContainer::Render()
  {
    // listen for input
    FGUI::INPUT.PullInput();

    if (!GetParentWidget())
    {
      if (FGUI::INPUT.IsKeyPressed(GetKey()))
      {
        SetState(!GetState());
      }

      if (GetState())
      {
        Update();
        Geometry(FGUI::WIDGET_STATUS::NONE);
        Tooltip();
        Cursor();
      }
    }
  }

  void CContainer::SaveToFile(std::string file)
  {
    nlohmann::json jsModule;

    if (m_prgpWidgets.empty())
    {
      return;
    }

    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      // save widget state
      pWidgets->Save(jsModule);
    }

    std::ofstream ofsFileToSave(file);

    if (ofsFileToSave.fail())
    {
      return; // TODO: handle this properly
    }

    // write the file
    ofsFileToSave << std::setw(4) << jsModule << std::endl;
  }

  void CContainer::LoadFromFile(std::string file)
  {
    nlohmann::json jsModule;

    if (m_prgpWidgets.empty())
    {
      return;
    }

    std::ifstream ifsFileToLoad(file, std::ifstream::binary);

    if (ifsFileToLoad.fail())
    {
      return; // TODO: handle this properly
    }

    try
    {
      jsModule = nlohmann::json::parse(ifsFileToLoad);
    }
    catch (const nlohmann::json::exception &)
    {
      return;
    }

    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      pWidgets->Load(jsModule);
    }
  }

  void CContainer::SetState(bool state)
  {
    m_bIsOpened = state;
  }

  bool CContainer::GetState()
  {
    return m_bIsOpened;
  }

  void CContainer::SetScrollBarState(bool state)
  {
    m_bScrollBarState = state;
  }

  bool CContainer::GetScrollBarState()
  {
    return m_bScrollBarState;
  }

  int CContainer::GetScrollOffset()
  {
    return m_iWidgetScrollOffset;
  }

  int CContainer::GetScrollOffsetX()
  {
    return m_iWidgetScrollOffsetX;
  }

  void CContainer::SetFocusedWidget(std::shared_ptr<FGUI::CWidgets> widget)
  {
    if (widget)
    {
      m_pFocusedWidget = widget;

      if (m_pFocusedWidget)
      {
        m_bIsFocusingOnWidget = true;
      }
    }
    else
    {
      m_pFocusedWidget.reset();

      if (!m_pFocusedWidget)
      {
        m_bIsFocusingOnWidget = false;
      }
    }
  }

  std::shared_ptr<FGUI::CWidgets> CContainer::GetFocusedWidget()
  {
    return m_pFocusedWidget;
  }

  void CContainer::AddCallback(std::function<void()> callback)
  {
    m_fnctCallback = callback;
  }

  void CContainer::SetKey(unsigned int key)
  {
    m_uiKey = key;
  }

  unsigned int CContainer::GetKey()
  {
    return m_uiKey;
  }

  void CContainer::AddWidget(std::shared_ptr<FGUI::CWidgets> widget, bool padding)
  {
    if (!widget)
    {
      return;
    }

    // set the parent widget
    widget->SetParentWidget(shared_from_this());

    // configure padding
    if (padding)
    {
      static constexpr int iScrollBarWidth = 15;

      if (GetParentWidget())
      {
        if (m_bScrollBarState)
        {
          widget->SetSize(m_dmSize.m_iWidth - (widget->GetPosition().m_iX * 2) - iScrollBarWidth, widget->GetSize().m_iHeight);
        }
        else
        {
          widget->SetSize(m_dmSize.m_iWidth - (widget->GetPosition().m_iX * 2), widget->GetSize().m_iHeight);
        }
      }
      else
      {
        widget->SetSize(m_dmSize.m_iWidth - (widget->GetPosition().m_iX * 2), widget->GetSize().m_iHeight);
      }
    }

    // pupulate container
    m_prgpWidgets.emplace_back(widget);

    // re-sort widgets
    if (widget->GetFlags(WIDGET_FLAG::DRAW_FIRST) && widget->GetType() == static_cast<int>(WIDGET_TYPE::CONTAINER))
    {
      // check if the widget is a groupbox Container
      if (widget->GetParentWidget())
      {
        m_prgpWidgets.erase(std::remove(m_prgpWidgets.begin(), m_prgpWidgets.end(), widget), m_prgpWidgets.end());
        m_prgpWidgets.insert(m_prgpWidgets.begin(), widget);
      }
    }
  }

  bool CContainer::SelectTab(const std::string& title)
  {
    for (const std::shared_ptr<FGUI::CWidgets>& pWidget : m_prgpWidgets)
    {
      if (!pWidget)
      {
        continue;
      }

      switch (pWidget->GetType())
      {
      case static_cast<int>(WIDGET_TYPE::TABPANEL):
        if (std::static_pointer_cast<FGUI::CTabPanel>(pWidget)->Select(title))
        {
          return true;
        }
        break;
      case static_cast<int>(WIDGET_TYPE::CONTAINER):
        if (std::static_pointer_cast<FGUI::CContainer>(pWidget)->SelectTab(title))
        {
          return true;
        }
        break;
      default:
        break;
      }
    }

    return false;
  }

  void CContainer::ApplyHoverCursor(const std::shared_ptr<FGUI::CWidgets>& widget)
  {
    if (!widget)
    {
      return;
    }

    switch (widget->GetType())
    {
    case static_cast<int>(WIDGET_TYPE::CONTAINER):
      SetCursor(std::static_pointer_cast<FGUI::CContainer>(widget)->GetCursor());
      break;
    case static_cast<int>(WIDGET_TYPE::TEXTBOX):
      SetCursor(CURSOR_STYLE::IBEAM);
      break;
    case static_cast<int>(WIDGET_TYPE::LABEL):
      if (std::static_pointer_cast<FGUI::CLabel>(widget)->HasAction())
      {
        SetCursor(CURSOR_STYLE::HAND);
      }
      break;
    default:
      SetCursor(CURSOR_STYLE::HAND);
      break;
    }
  }

  void CContainer::SetCursor(FGUI::CURSOR_STYLE style)
  {
    m_nCursorStyle = static_cast<int>(style);
  }

  FGUI::CURSOR_STYLE CContainer::GetCursor()
  {
    return static_cast<FGUI::CURSOR_STYLE>(m_nCursorStyle);
  }

  int CContainer::ContentEdge(bool horizontal)
  {
    int iEdge = 0;

    for (const std::shared_ptr<FGUI::CWidgets> &pWidget : m_prgpWidgets)
    {
      if (!pWidget || !pWidget->IsUnlocked())
      {
        continue;
      }

      const int iFar = horizontal ? pWidget->GetPosition().m_iX + pWidget->GetSize().m_iWidth : pWidget->GetPosition().m_iY + pWidget->GetSize().m_iHeight;
      iEdge = std::max(iEdge, iFar);
    }

    return iEdge;
  }

  float CContainer::ScrollMax(bool horizontal)
  {
    if (m_bScrollBarState)
    {
      return 0.f;
    }

    const int iContent = ContentEdge(horizontal);
    const int iLimit = horizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight;
    int iInset = 16;

    if (!GetParentWidget())
    {
      iInset += horizontal ? 10 : 35;
    }

    return static_cast<float>(std::max(0, iContent + iInset - iLimit));
  }

  int CContainer::BuildScrollCues(SScrollCue cues[4])
  {
    const float flMaxX = ScrollMax(true);
    const float flMaxY = ScrollMax(false);

    if (flMaxX <= 0.f && flMaxY <= 0.f)
    {
      return 0;
    }

    const bool bWindow = !GetParentWidget();
    const FGUI::AREA arPanel = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
    const int iRadius = bWindow ? 14 : 10;
    const int iTop = bWindow ? arPanel.m_iTop + 34 : arPanel.m_iTop;
    const int iHeight = bWindow ? arPanel.m_iBottom - 34 : arPanel.m_iBottom;
    constexpr int kCue = 26;
    int iCount = 0;

    if (flMaxY > 0.f)
    {
      const float flTop = std::min(m_scroll.Target() / 36.f, 1.f);
      const float flBottom = std::min((flMaxY - m_scroll.Target()) / 36.f, 1.f);
      cues[iCount++] = {arPanel.m_iLeft, iTop, arPanel.m_iRight, kCue, false, false, flTop, bWindow ? 0 : iRadius, bWindow ? 0 : 1};
      cues[iCount++] = {arPanel.m_iLeft, arPanel.m_iTop + arPanel.m_iBottom - kCue, arPanel.m_iRight, kCue, true, false, flBottom, iRadius, 2};
    }

    if (flMaxX > 0.f)
    {
      const float flLeft = std::min(m_scrollX.Target() / 36.f, 1.f);
      const float flRight = std::min((flMaxX - m_scrollX.Target()) / 36.f, 1.f);
      cues[iCount++] = {arPanel.m_iLeft, iTop, kCue, iHeight, false, true, flLeft, iRadius, bWindow ? 5 : 6};
      cues[iCount++] = {arPanel.m_iLeft + arPanel.m_iRight - kCue, iTop, kCue, iHeight, true, true, flRight, iRadius, bWindow ? 8 : 7};
    }

    return iCount;
  }

  bool CContainer::CursorOnScrollCue()
  {
    if (m_pFocusedWidget && FGUI::INPUT.IsCursorInArea(m_pFocusedWidget->InteractiveArea()))
    {
      return false;
    }

    SScrollCue cues[4] = {};
    const int iCount = BuildScrollCues(cues);

    for (int i = 0; i < iCount; ++i)
    {
      if (cues[i].m_flAmount <= 0.01f)
      {
        continue;
      }

      if (FGUI::INPUT.IsCursorInArea({cues[i].m_iX, cues[i].m_iY, cues[i].m_iWidth, cues[i].m_iHeight}))
      {
        return true;
      }
    }

    return false;
  }

  void CContainer::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);
    bool bGroup = false;

    // if the container doesn't have a parent widget, it will behave like a normal window
    if (!GetParentWidget())
    {
      FGUI::STYLE.Panel(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, 14, false, true);
      FGUI::RENDER.Rectangle(arWidgetRegion.m_iLeft + 12, arWidgetRegion.m_iTop + 33, arWidgetRegion.m_iRight - 24, 2, FGUI::STYLE.Border());

      m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);
      dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

      if (m_strTitle.length() > 0)
      {
        const int iTitleW = dmTitleTextSize.m_iWidth + 16;
        const int iTitleH = dmTitleTextSize.m_iHeight + 4;
        const int iTitleX = arWidgetRegion.m_iLeft + (arWidgetRegion.m_iRight - iTitleW) / 2;
        const int iTitleY = arWidgetRegion.m_iTop + (33 - iTitleH) / 2;
        FGUI::RENDER.RoundedRectangle(iTitleX, iTitleY, iTitleW, iTitleH, 4, FGUI::STYLE.Surface());
        FGUI::RENDER.Text(iTitleX + 8, iTitleY + 2, m_anyFont, FGUI::STYLE.Text(), m_strTitle);
      }

      // if the container has a function
      if (m_fnctCallback)
      {
        // invoke function
        m_fnctCallback();
      }
    }
    else // otherwise, behave like a normal groupbox
    {
      bGroup = true;
      m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);
      dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

      FGUI::STYLE.GroupBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom);

      if (m_bScrollBarState && !m_prgpWidgets.empty())
      {
        FGUI::AREA arScrollBarRegion = {(arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) - 15, arWidgetRegion.m_iTop, 15, m_dmSize.m_iHeight};

        static constexpr FGUI::DIMENSION dmScrollBarThumbWidth = {8, 5};

        const auto pLastWidget = m_prgpWidgets.back();
        const float flContentY = static_cast<float>(pLastWidget->GetPosition().m_iY);
        const float flViewHeight = static_cast<float>(m_dmSize.m_iHeight);
        const float flLastHeight = static_cast<float>(pLastWidget->GetSize().m_iHeight);

        float flScrollbarThumbSize = flViewHeight;
        float flScrollbarThumbPosition = 0.f;

        if (flContentY > 1.f)
        {
          flScrollbarThumbSize = ((flViewHeight - flLastHeight) / flContentY) * (flViewHeight - flLastHeight);

          const float flDenom = (flContentY + flLastHeight) - (flViewHeight - 10.f);
          if (flDenom > 0.f)
          {
            flScrollbarThumbPosition = ((flViewHeight - 10.f) - flScrollbarThumbSize) * (static_cast<float>(m_iWidgetScrollOffset) / flDenom);
          }
        }

        if (flScrollbarThumbSize < static_cast<float>(dmScrollBarThumbWidth.m_iHeight))
        {
          flScrollbarThumbSize = static_cast<float>(dmScrollBarThumbWidth.m_iHeight);
        }

        FGUI::RENDER.RoundedRectangle(arScrollBarRegion.m_iLeft, arScrollBarRegion.m_iTop, arScrollBarRegion.m_iRight, arScrollBarRegion.m_iBottom, 6, FGUI::STYLE.Track());
        FGUI::RENDER.RoundedRectangle((arScrollBarRegion.m_iLeft + 4), (arScrollBarRegion.m_iTop + flScrollbarThumbPosition) + 5, dmScrollBarThumbWidth.m_iWidth, static_cast<int>(flScrollbarThumbSize), 4, FGUI::STYLE.Accent(), false, false);
      }
    }

    // this will tell the container to skip focused widgets (so it can be drawned after all other widgets)
    bool bSkipWidget = false;

    // this will hold the current skipped widget
    std::shared_ptr<FGUI::CWidgets> pWidgetToSkip = nullptr;

    if (m_bIsFocusingOnWidget)
    {
      if (m_pFocusedWidget)
      {
        // set the widget that will be skipped
        pWidgetToSkip = m_pFocusedWidget;

        // tell the container to skip this widget
        bSkipWidget = true;
      }
    }

    const bool bWindow = !GetParentWidget();
    const bool bClipContent = ScrollMax(true) > 0.f || ScrollMax(false) > 0.f;

    if (bClipContent)
    {
      const int iClipY = bWindow ? arWidgetRegion.m_iTop + 34 : arWidgetRegion.m_iTop + 1;
      const int iClipH = bWindow ? arWidgetRegion.m_iBottom - 35 : arWidgetRegion.m_iBottom - 2;
      FGUI::RENDER.PushClip(arWidgetRegion.m_iLeft + 1, iClipY, arWidgetRegion.m_iRight - 2, iClipH);
    }

    // iterate over the rest of the widgets
    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      // if a widget is currently being skipped
      if (bSkipWidget)
      {
        // we don't want to draw the skipped widget here
        if (pWidgetToSkip == pWidgets)
        {
          continue;
        }
      }

      // check if widgets are unlocked
      if (pWidgets && pWidgets->IsUnlocked() && pWidgets->GetFlags(WIDGET_FLAG::DRAWABLE))
      {
        // tell if the widget is being hovered or not
        FGUI::WIDGET_STATUS wsWidgetStatus = FGUI::WIDGET_STATUS::NONE;

        FGUI::AREA arWidgetsRegion = {pWidgets->GetAbsolutePosition().m_iX, pWidgets->GetAbsolutePosition().m_iY, pWidgets->GetSize().m_iWidth, pWidgets->GetSize().m_iHeight};

        if (m_bScrollBarState)
        {
          // check if the widgets are inside the boundaries of the groupbox
          if ((pWidgets->GetAbsolutePosition().m_iY + pWidgets->GetSize().m_iHeight) <= (GetAbsolutePosition().m_iY + GetSize().m_iHeight) && (pWidgets->GetAbsolutePosition().m_iY >= GetAbsolutePosition().m_iY))
          {
            if (FGUI::INPUT.IsCursorInArea(arWidgetsRegion) && !GetFocusedWidget())
            {
              wsWidgetStatus = FGUI::WIDGET_STATUS::HOVERED;
            }

            pWidgets->Geometry(wsWidgetStatus);
          }
        }
        else
        {
          if (FGUI::INPUT.IsCursorInArea(arWidgetsRegion) && !GetFocusedWidget())
          {
            wsWidgetStatus = FGUI::WIDGET_STATUS::HOVERED;
          }

          pWidgets->Geometry(wsWidgetStatus);
        }
      }
    }

    if (bClipContent)
    {
      FGUI::RENDER.PopClip();

      SScrollCue cues[4] = {};
      const int iCueCount = BuildScrollCues(cues);

      for (int iCue = 0; iCue < iCueCount; ++iCue)
      {
        FGUI::STYLE.ScrollCue(cues[iCue].m_iX, cues[iCue].m_iY, cues[iCue].m_iWidth, cues[iCue].m_iHeight, cues[iCue].m_bTowardEnd, cues[iCue].m_bHorizontal, cues[iCue].m_flAmount, cues[iCue].m_iRadius, cues[iCue].m_iCorners);
      }
    }

    // The top fade covers the edge the title sits on, so the label is drawn after it.
    if (bGroup && m_strTitle.length() > 0)
    {
      const int iTitleX = arWidgetRegion.m_iLeft + 12;
      const int iTitleY = arWidgetRegion.m_iTop - (dmTitleTextSize.m_iHeight / 2);
      FGUI::RENDER.RoundedRectangle(iTitleX - 6, iTitleY - 1, dmTitleTextSize.m_iWidth + 12, dmTitleTextSize.m_iHeight + 2, 4, FGUI::STYLE.Surface());
      FGUI::RENDER.Text(iTitleX, iTitleY, m_anyFont, FGUI::STYLE.Text(), m_strTitle);
    }

    // now the container can draw skipped widgets
    if (bSkipWidget)
    {
      // check if the skipped widget can be drawned
      if (pWidgetToSkip && pWidgetToSkip->IsUnlocked() && pWidgetToSkip->GetFlags(WIDGET_FLAG::DRAWABLE))
      {
        // tell if the widget is being hovered or not
        FGUI::WIDGET_STATUS wsSkippedWidgetStatus = FGUI::WIDGET_STATUS::NONE;

        FGUI::AREA arSkippedWidgetRegion = {pWidgetToSkip->GetAbsolutePosition().m_iX, pWidgetToSkip->GetAbsolutePosition().m_iY, pWidgetToSkip->GetSize().m_iWidth, pWidgetToSkip->GetSize().m_iHeight};

        if (m_bScrollBarState)
        {
          // check if the widgets are inside the boundaries of the groupbox
          if ((pWidgetToSkip->GetAbsolutePosition().m_iY + pWidgetToSkip->GetSize().m_iHeight) <= (GetAbsolutePosition().m_iY + GetSize().m_iHeight) && (pWidgetToSkip->GetAbsolutePosition().m_iY >= GetAbsolutePosition().m_iY))
          {
            if (FGUI::INPUT.IsCursorInArea(arSkippedWidgetRegion))
            {
              wsSkippedWidgetStatus = FGUI::WIDGET_STATUS::HOVERED;
            }

            pWidgetToSkip->Geometry(wsSkippedWidgetStatus);
          }
        }
        else
        {
          if (FGUI::INPUT.IsCursorInArea(arSkippedWidgetRegion))
          {
            wsSkippedWidgetStatus = FGUI::WIDGET_STATUS::HOVERED;
          }

          pWidgetToSkip->Geometry(wsSkippedWidgetStatus);
        }
      }
    }

    IGNORE_ARGS(status);
  }

  void CContainer::Update()
  {
    // reset cursor
    SetCursor(CURSOR_STYLE::ARROW);

    // check if the container is behaving like a window
    if (!GetParentWidget())
    {
      if (GetFlags(WIDGET_FLAG::FULLSCREEN))
      {
        // change container size
        SetSize(FGUI::RENDER.GetScreenSize());
      }

      FGUI::AREA arDraggableArea = {m_ptPosition.m_iX, m_ptPosition.m_iY, m_dmSize.m_iWidth, 30};

      static bool bIsDraggingContainer = false;

      if (FGUI::INPUT.IsCursorInArea(arDraggableArea))
      {
        if (FGUI::INPUT.IsKeyHeld(MOUSE_1))
        {
          bIsDraggingContainer = true;
        }
      }

      // if the user started dragging the container
      if (bIsDraggingContainer)
      {
        FGUI::POINT ptCursorPosDelta = FGUI::INPUT.GetCursorPosDelta();

        // move container
        m_ptPosition.m_iX += ptCursorPosDelta.m_iX;
        m_ptPosition.m_iY += ptCursorPosDelta.m_iY;

        if (GetFlags(WIDGET_FLAG::LIMIT))
        {
          m_ptPosition.m_iX = std::clamp(m_ptPosition.m_iX, 0, (FGUI::RENDER.GetScreenSize().m_iWidth - m_dmSize.m_iWidth));
          m_ptPosition.m_iY = std::clamp(m_ptPosition.m_iY, 0, (FGUI::RENDER.GetScreenSize().m_iHeight - m_dmSize.m_iHeight));
        }

        // change cursor
        SetCursor(CURSOR_STYLE::MOVE);
      }

      if (FGUI::INPUT.IsKeyReleased(MOUSE_1))
      {
        bIsDraggingContainer = false;
      }
    }
    else // if the container is behaving like a groupbox
    {
      if (m_bScrollBarState)
      {
        static bool bIsDraggingThumb = false;

        FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
        FGUI::AREA arScrollBarRegion = {(arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) - 15, arWidgetRegion.m_iTop, 15, arWidgetRegion.m_iBottom};

        if (FGUI::INPUT.IsCursorInArea(arScrollBarRegion))
        {
          // change cursor
          SetCursor(CURSOR_STYLE::HAND);

          if (FGUI::INPUT.IsKeyPressed(MOUSE_1))
          {
            bIsDraggingThumb = true;
          }
        }

        if (bIsDraggingThumb)
        {
          FGUI::POINT ptCursorPosDelta = FGUI::INPUT.GetCursorPosDelta();

          static constexpr int iLinesToScroll = 2; // NOTE: feel free to change this

          if (FGUI::INPUT.IsKeyHeld(MOUSE_1))
          {
            m_iWidgetScrollOffset += (ptCursorPosDelta.m_iY * iLinesToScroll);
          }
          else
          {
            bIsDraggingThumb = false;
          }

          // disable scrolling if a widget is being focused
          if (GetFocusedWidget())
          {
            bIsDraggingThumb = false;
          }
        }

        if (m_prgpWidgets.empty())
        {
          m_iWidgetScrollOffset = 0;
        }
        else
        {
          const auto pLastWidget = m_prgpWidgets.back();
          m_iWidgetScrollOffset = std::clamp(m_iWidgetScrollOffset, 0, std::max(0, ((pLastWidget->GetPosition().m_iY + (pLastWidget->GetSize().m_iHeight + 15))) - m_dmSize.m_iHeight));
        }
      }
    }

    // this will tell the container to skip focused widgets (so it can be drawned after all other widgets)
    bool bSkipWidget = false;

    // this will hold the current skipped widget
    std::shared_ptr<FGUI::CWidgets> pWidgetToSkip = nullptr;

    // handle skipped widgets first
    if (m_bIsFocusingOnWidget)
    {
      // check if the skipped widget can be used
      if (m_pFocusedWidget && m_pFocusedWidget->IsUnlocked())
      {
        // tell the container to skip this widget
        bSkipWidget = true;

        // assign the widget that will be skipped
        pWidgetToSkip = m_pFocusedWidget;

        FGUI::AREA arSkippedWidgetRegion = {pWidgetToSkip->GetAbsolutePosition().m_iX, pWidgetToSkip->GetAbsolutePosition().m_iY, pWidgetToSkip->GetSize().m_iWidth, pWidgetToSkip->GetSize().m_iHeight};

        if (m_bScrollBarState)
        {
          if ((pWidgetToSkip->GetAbsolutePosition().m_iY + pWidgetToSkip->GetSize().m_iHeight) <= (GetAbsolutePosition().m_iY + GetSize().m_iHeight) && (pWidgetToSkip->GetAbsolutePosition().m_iY >= GetAbsolutePosition().m_iY))
          {
            pWidgetToSkip->Update();

            // check if the skipped widget can be clicked
            if (GetFocusedWidget() && GetFocusedWidget()->GetFlags(WIDGET_FLAG::CLICKABLE) && FGUI::INPUT.IsCursorInArea(arSkippedWidgetRegion) && FGUI::INPUT.IsKeyPressed(MOUSE_1) && bSkipWidget && !CursorOnScrollCue())
            {
              pWidgetToSkip->Input();

              // loose unfocus
              SetFocusedWidget(nullptr);

              // reset focused widget state
              pWidgetToSkip.reset();
            }
          }
        }
        else
        {
          pWidgetToSkip->Update();

          // check if the skipped widget can be clicked
          if (GetFocusedWidget() && GetFocusedWidget()->GetFlags(WIDGET_FLAG::CLICKABLE) && FGUI::INPUT.IsCursorInArea(arSkippedWidgetRegion) && FGUI::INPUT.IsKeyPressed(MOUSE_1) && bSkipWidget && !CursorOnScrollCue())
          {
            pWidgetToSkip->Input();

            // unfocus widget
            SetFocusedWidget(nullptr);

            // reset focused widget state
            pWidgetToSkip.reset();
          }
        }

        // change cursor
        if (pWidgetToSkip && FGUI::INPUT.IsCursorInArea(arSkippedWidgetRegion) && pWidgetToSkip->GetType() != static_cast<int>(WIDGET_TYPE::TABPANEL) && bSkipWidget)
        {
          ApplyHoverCursor(pWidgetToSkip);
        }
      }
    }

    // iterate over the rest of the widgets
    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      if (pWidgets->IsUnlocked())
      {
        // if a widget is currently being skipped
        if (bSkipWidget)
        {
          // we don't want to handle skipped widgets here
          if (pWidgetToSkip == pWidgets)
          {
            continue;
          }
        }

        FGUI::AREA arWidgetRegion = {0, 0, 0, 0};
        bool bRegionValid = false;
        const bool bCovered = m_pFocusedWidget && m_pFocusedWidget != pWidgets && FGUI::INPUT.IsCursorInArea(m_pFocusedWidget->InteractiveArea());

        if (m_bScrollBarState)
        {
          if ((pWidgets->GetAbsolutePosition().m_iY + pWidgets->GetSize().m_iHeight) <= (GetAbsolutePosition().m_iY + GetSize().m_iHeight) && (pWidgets->GetAbsolutePosition().m_iY >= GetAbsolutePosition().m_iY))
          {
            pWidgets->Update();

            // if the widget is a CheckBox allow input if the user clicks on its title
            if (pWidgets->GetType() == static_cast<int>(WIDGET_TYPE::CHECKBOX))
            {
              // get the text size of the CheckBox title
              FGUI::DIMENSION dmCheckBoxTitleTextSize = FGUI::RENDER.GetTextSize(pWidgets->GetFont(), pWidgets->GetTitle());

              arWidgetRegion = {pWidgets->GetAbsolutePosition().m_iX, pWidgets->GetAbsolutePosition().m_iY, (pWidgets->GetSize().m_iWidth + dmCheckBoxTitleTextSize.m_iWidth) + 5, pWidgets->GetSize().m_iHeight};
            }
            else
            {
              arWidgetRegion = {pWidgets->GetAbsolutePosition().m_iX, pWidgets->GetAbsolutePosition().m_iY, pWidgets->GetSize().m_iWidth, pWidgets->GetSize().m_iHeight};
            }

            bRegionValid = true;

            // check if the widget can be clicked
            if (pWidgets->GetFlags(WIDGET_FLAG::CLICKABLE) && FGUI::INPUT.IsCursorInArea(arWidgetRegion) && FGUI::INPUT.IsKeyPressed(MOUSE_1) && !bSkipWidget && !bCovered && !CursorOnScrollCue())
            {
              pWidgets->Input();

              if (pWidgets->GetFlags(WIDGET_FLAG::FOCUSABLE))
              {
                SetFocusedWidget(pWidgets);
              }
              else
              {
                SetFocusedWidget(nullptr);
              }
            }
          }
        }
        else
        {
          pWidgets->Update();

          // if the widget is a CheckBox allow input if the user clicks on its title
          if (pWidgets->GetType() == static_cast<int>(WIDGET_TYPE::CHECKBOX))
          {
            // get the text size of the CheckBox title
            FGUI::DIMENSION dmCheckBoxTitleTextSize = FGUI::RENDER.GetTextSize(pWidgets->GetFont(), pWidgets->GetTitle());

            arWidgetRegion = {pWidgets->GetAbsolutePosition().m_iX, pWidgets->GetAbsolutePosition().m_iY, (pWidgets->GetSize().m_iWidth + dmCheckBoxTitleTextSize.m_iWidth) + 5, pWidgets->GetSize().m_iHeight};
          }
          else
          {
            arWidgetRegion = {pWidgets->GetAbsolutePosition().m_iX, pWidgets->GetAbsolutePosition().m_iY, pWidgets->GetSize().m_iWidth, pWidgets->GetSize().m_iHeight};
          }

          bRegionValid = true;

          // check if the widget can be clicked
          if (pWidgets->GetFlags(WIDGET_FLAG::CLICKABLE) && FGUI::INPUT.IsCursorInArea(arWidgetRegion) && FGUI::INPUT.IsKeyPressed(MOUSE_1) && !bSkipWidget && !bCovered && !CursorOnScrollCue())
          {
            pWidgets->Input();

            if (pWidgets->GetFlags(WIDGET_FLAG::FOCUSABLE))
            {
              SetFocusedWidget(pWidgets);
            }
            else
            {
              SetFocusedWidget(nullptr);
            }
          }
        }

        // change cursor
        if (bRegionValid && pWidgets && FGUI::INPUT.IsCursorInArea(arWidgetRegion) && pWidgets->GetType() != static_cast<int>(WIDGET_TYPE::TABPANEL) && !bSkipWidget && !bCovered)
        {
          ApplyHoverCursor(pWidgets);
        }
      }
    }

    if (!m_bScrollBarState)
    {
      const float flMaxY = ScrollMax(false);
      const float flMaxX = ScrollMax(true);
      FGUI::AREA arPanel = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

      if ((flMaxX > 0.f || flMaxY > 0.f) && FGUI::INPUT.IsCursorInArea(arPanel) && !(m_pFocusedWidget && FGUI::INPUT.IsCursorInArea(m_pFocusedWidget->InteractiveArea())))
      {
        const int iWheel = FGUI::INPUT.ConsumeWheel();
        const bool bSideways = FGUI::INPUT.IsKeyHeld(KEY_LSHIFT) || FGUI::INPUT.IsKeyHeld(KEY_RSHIFT) || flMaxY <= 0.f;

        if (iWheel != 0)
        {
          if (bSideways && flMaxX > 0.f)
          {
            m_scrollX.Nudge(static_cast<float>(-iWheel * 36), flMaxX);
          }
          else if (flMaxY > 0.f)
          {
            m_scroll.Nudge(static_cast<float>(-iWheel * 36), flMaxY);
          }
        }

        SScrollCue cues[4] = {};
        const int iCueCount = BuildScrollCues(cues);

        for (int iCue = 0; iCue < iCueCount; ++iCue)
        {
          if (cues[iCue].m_flAmount <= 0.01f || !FGUI::INPUT.IsCursorInArea({cues[iCue].m_iX, cues[iCue].m_iY, cues[iCue].m_iWidth, cues[iCue].m_iHeight}))
          {
            continue;
          }

          const int iSteps = m_hold.Steps(FGUI::INPUT.IsKeyPressed(MOUSE_1), FGUI::INPUT.IsKeyHeld(MOUSE_1));

          if (iSteps == 0)
          {
            break;
          }

          const float flStep = static_cast<float>((cues[iCue].m_bTowardEnd ? iSteps : -iSteps) * 36);

          if (cues[iCue].m_bHorizontal)
          {
            m_scrollX.Nudge(flStep, flMaxX);
          }
          else
          {
            m_scroll.Nudge(flStep, flMaxY);
          }

          break;
        }
      }

      if (flMaxY <= 0.f)
      {
        m_scroll.Snap(0.f, 0.f);
      }
      else if (m_scroll.Target() > flMaxY)
      {
        m_scroll.SetTarget(flMaxY, flMaxY);
      }

      if (flMaxX <= 0.f)
      {
        m_scrollX.Snap(0.f, 0.f);
      }
      else if (m_scrollX.Target() > flMaxX)
      {
        m_scrollX.SetTarget(flMaxX, flMaxX);
      }

      m_scroll.Update();
      m_scrollX.Update();
      m_iWidgetScrollOffset = static_cast<int>(std::lround(m_scroll.Offset()));
      m_iWidgetScrollOffsetX = static_cast<int>(std::lround(m_scrollX.Offset()));
    }
  }

  void CContainer::Input()
  {
  }

  void CContainer::Save(nlohmann::json &module)
  {
    if (m_prgpWidgets.empty())
    {
      return;
    }

    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      if (pWidgets->GetType() == static_cast<int>(WIDGET_TYPE::CONTAINER))
      {
        pWidgets->Save(module);
      }
      else if (pWidgets->GetFlags(WIDGET_FLAG::SAVABLE)) // check if the widget can be saved
      {
        pWidgets->Save(module);
      }
    }
  }

  void CContainer::Load(nlohmann::json &module)
  {
    if (m_prgpWidgets.empty())
    {
      return;
    }

    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      if (pWidgets->GetType() == static_cast<int>(WIDGET_TYPE::CONTAINER))
      {
        pWidgets->Load(module);
      }
      else if (pWidgets->GetFlags(WIDGET_FLAG::SAVABLE)) // check if the widget can be loaded
      {
        pWidgets->Load(module);
      }
    }
  }

  void CContainer::Tooltip()
  {
    for (std::shared_ptr<FGUI::CWidgets> pWidgets : m_prgpWidgets)
    {
      // check if widgets are unlocked
      if (pWidgets && pWidgets->IsUnlocked() && pWidgets->GetFlags(WIDGET_FLAG::DRAWABLE))
      {
        // avoid drawing tooltips when a widget is being focused
        const auto pParent = std::static_pointer_cast<FGUI::CContainer>(pWidgets->GetParentWidget());
        if (pParent && !pParent->GetFocusedWidget())
        {
          FGUI::AREA arWidgetRegion = {pWidgets->GetAbsolutePosition().m_iX, pWidgets->GetAbsolutePosition().m_iY, pWidgets->GetSize().m_iWidth, pWidgets->GetSize().m_iHeight};

          if (FGUI::INPUT.IsCursorInArea(arWidgetRegion))
          {
            pWidgets->Tooltip();
          }
        }
      }
    }
  }

  void CContainer::Cursor()
  {
    FGUI::POINT ptCursorPos = FGUI::INPUT.GetCursorPos();

    switch (m_nCursorStyle)
    {
    case static_cast<int>(CURSOR_STYLE::ARROW):
    {
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 1, ptCursorPos.m_iY, 1, 17, {1, 1, 1});

      for (std::size_t i = 0; i < 11; i++)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 2 + i, ptCursorPos.m_iY + 1 + i, 1, 1, {1, 1, 1});
      }

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 8, ptCursorPos.m_iY + 12, 5, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 8, ptCursorPos.m_iY + 13, 1, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 9, ptCursorPos.m_iY + 14, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 10, ptCursorPos.m_iY + 16, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 8, ptCursorPos.m_iY + 18, 2, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 7, ptCursorPos.m_iY + 16, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 6, ptCursorPos.m_iY + 14, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 5, ptCursorPos.m_iY + 13, 1, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 4, ptCursorPos.m_iY + 14, 1, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 3, ptCursorPos.m_iY + 15, 1, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 2, ptCursorPos.m_iY + 16, 1, 1, {1, 1, 1});

      for (std::size_t i = 0; i < 4; i++)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 2 + i, ptCursorPos.m_iY + 2 + i, 1, 14 - (i * 2), {245, 245, 254});
      }

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 6, ptCursorPos.m_iY + 6, 1, 8, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 7, ptCursorPos.m_iY + 7, 1, 9, {245, 245, 254});

      for (std::size_t i = 0; i < 4; i++)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 8 + i, ptCursorPos.m_iY + 8 + i, 1, 4 - i, {245, 245, 254});
      }

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 8, ptCursorPos.m_iY + 14, 1, 4, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 9, ptCursorPos.m_iY + 16, 1, 2, {245, 245, 254});

      break;
    }
    case static_cast<int>(CURSOR_STYLE::IBEAM):
    {
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3, ptCursorPos.m_iY - 8, 7, 3, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3, ptCursorPos.m_iY + 6, 7, 3, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 1, ptCursorPos.m_iY - 6, 3, 13, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 2, ptCursorPos.m_iY - 7, 5, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 2, ptCursorPos.m_iY + 7, 5, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX, ptCursorPos.m_iY - 6, 1, 13, {245, 245, 254});
      break;
    }
    case static_cast<int>(CURSOR_STYLE::HAND):
    {
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 6, ptCursorPos.m_iY + 5 + 5 + -5, 7, 9, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5, ptCursorPos.m_iY + 5 + 7 + -5, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 1, ptCursorPos.m_iY + 5 + 6 + -5, 1, 1, {1, 1, 1});

      for (std::size_t i = 0; i < 3; ++i)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 2 + i, ptCursorPos.m_iY + 5 + 6 + i + -5, 1, 1, {1, 1, 1});
      }

      for (std::size_t i = 0; i < 4; ++i)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 1 + i, ptCursorPos.m_iY + 5 + 9 + i + -5, 1, 1, {1, 1, 1});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 1 + i, ptCursorPos.m_iY + 5 + 7 + i + -5, 1, 1, {245, 245, 254});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 2 + i, ptCursorPos.m_iY + 5 + 7 + i + -5, 1, 1, {245, 245, 254});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 1 + i, ptCursorPos.m_iY + 5 + 8 + i + -5, 1, 1, {245, 245, 254});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 3 + i, ptCursorPos.m_iY + 5 + 11 + i + -5, 1, 1, {245, 245, 254});
      }

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 4, ptCursorPos.m_iY + 5 + 1 + -5, 1, 7, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 5, ptCursorPos.m_iY + 5 + 0 + -5, 2, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 5, ptCursorPos.m_iY + 5 + 15 + -5, 5, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 7, ptCursorPos.m_iY + 5 + 1 + -5, 1, 6, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 8, ptCursorPos.m_iY + 5 + 4 + -5, 4, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 10, ptCursorPos.m_iY + 5 + 5 + -5, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 12, ptCursorPos.m_iY + 5 + 5 + -5, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 13, ptCursorPos.m_iY + 5 + 5 + -5, 1, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 14, ptCursorPos.m_iY + 5 + 6 + -5, 1, 5, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 13, ptCursorPos.m_iY + 5 + 11 + -5, 1, 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 12, ptCursorPos.m_iY + 5 + 13 + -5, 1, 3, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 5, ptCursorPos.m_iY + 5 + 1 + -5, 2, 13, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 7, ptCursorPos.m_iY + 5 + 14 + -5, 3, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 13, ptCursorPos.m_iY + 5 + 6 + -5, 1, 5, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 11, ptCursorPos.m_iY + 5 + 14 + -5, 1, 1, {245, 245, 254});

      for (std::size_t i = 0; i < 2; ++i)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 10 + i, ptCursorPos.m_iY + 5 + 14 + i + -5, 1, 1, {1, 1, 1});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 4 + i, ptCursorPos.m_iY + 5 + 13 + i + -5, 1, 1, {1, 1, 1});
      }

      break;
    }
    case static_cast<int>(CURSOR_STYLE::PIPETTE):
    {
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX, ptCursorPos.m_iY + 14 + -15, 1, 1, {1, 1, 1});

      for (std::size_t i = 0; i < 2; ++i)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + i, ptCursorPos.m_iY + 13 - i + -15, 1, 1, {1, 1, 1});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 1 + i, ptCursorPos.m_iY + 14 - i + -15, 1, 1, {1, 1, 1});
      }

      for (std::size_t i = 0; i < 6; ++i)
      {
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 1 + i, ptCursorPos.m_iY + 11 - i + -15, 1, 1, {1, 1, 1});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 3 + i, ptCursorPos.m_iY + 13 - i + -15, 1, 1, {1, 1, 1});

        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 2 + i, ptCursorPos.m_iY + 11 - i + -15, 1, 1, {245, 245, 254});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 3 + i, ptCursorPos.m_iY + 12 - i + -15, 1, 1, {245, 245, 254});
        FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 2 + i, ptCursorPos.m_iY + 12 - i + -15, 1, 1, {245, 245, 254});
      }

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 8, ptCursorPos.m_iY + 6 + -15, 1, 1, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 7, ptCursorPos.m_iY + 3 + -15, 6, 3, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 9, ptCursorPos.m_iY + 2 + -15, 3, 6, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 11, ptCursorPos.m_iY + -15, 3, 5, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX + 10, ptCursorPos.m_iY + 1 + -15, 5, 3, {1, 1, 1});

      break;
    }
    case static_cast<int>(CURSOR_STYLE::MOVE):
    {
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 - 1, ptCursorPos.m_iY - 1 - 1, 5 + 2, 1 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4 - 1, ptCursorPos.m_iY - 2 - 1, 3 + 2, 1 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - 1, ptCursorPos.m_iY - 3 - 1, 1 + 2, 1 + 2, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5, ptCursorPos.m_iY - 1, 5, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4, ptCursorPos.m_iY - 2, 3, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3, ptCursorPos.m_iY - 3, 1, 1, {245, 245, 254});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - 7 - 1, ptCursorPos.m_iY + 11 - 7 - 1, 1 + 2, 5 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4 - 7 - 1, ptCursorPos.m_iY + 12 - 7 - 1, 1 + 2, 3 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 - 7 - 1, ptCursorPos.m_iY + 13 - 7 - 1, 1 + 2, 1 + 2, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - 7, ptCursorPos.m_iY + 11 - 7, 1, 5, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4 - 7, ptCursorPos.m_iY + 12 - 7, 1, 3, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 - 7, ptCursorPos.m_iY + 13 - 7, 1, 1, {245, 245, 254});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 - 1, ptCursorPos.m_iY + 12 - 1, 5 + 2, 1 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4 - 1, ptCursorPos.m_iY + 13 - 1, 3 + 2, 1 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - 1, ptCursorPos.m_iY + 14 - 1, 1 + 2, 1 + 2, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5, ptCursorPos.m_iY + 12, 5, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4, ptCursorPos.m_iY + 13, 3, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3, ptCursorPos.m_iY + 14, 1, 1, {245, 245, 254});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 9 - 1, ptCursorPos.m_iY + 11 - 7 - 1, 1 + 2, 5 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4 + 9 - 1, ptCursorPos.m_iY + 12 - 7 - 1, 1 + 2, 3 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 + 9 - 1, ptCursorPos.m_iY + 13 - 7 - 1, 1 + 2, 1 + 2, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 5 + 9, ptCursorPos.m_iY + 11 - 7, 1, 5, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 4 + 9, ptCursorPos.m_iY + 12 - 7, 1, 3, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 + 9, ptCursorPos.m_iY + 13 - 7, 1, 1, {245, 245, 254});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - (12 / 2) - 1, ptCursorPos.m_iY + (12 / 2) - 1, 13 + 2, 1 + 2, {1, 1, 1});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - 1, ptCursorPos.m_iY - 1, 1 + 2, 12 + 2, {1, 1, 1});

      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3 - (12 / 2), ptCursorPos.m_iY + (12 / 2), 13, 1, {245, 245, 254});
      FGUI::RENDER.Rectangle(ptCursorPos.m_iX - 3, ptCursorPos.m_iY, 1, 12, {245, 245, 254});

      break;
    }
    default:
      return;
    }
  }

} // namespace FGUI