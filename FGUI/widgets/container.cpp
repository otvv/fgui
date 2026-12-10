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

namespace
{
  // Checkbox and color picker draw their title beside the control, outside the widget box.
  int BesideTitle(const std::shared_ptr<FGUI::CWidgets> &widget)
  {
    if (!widget || widget->GetTitle().empty())
    {
      return 0;
    }

    int iGap = 0;

    switch (widget->GetType())
    {
    case static_cast<int>(FGUI::WIDGET_TYPE::CHECKBOX):
      iGap = 5;
      break;
    case static_cast<int>(FGUI::WIDGET_TYPE::COLORPICKER):
      iGap = 8;
      break;
    default:
      return 0;
    }

    int iWidth = FGUI::RENDER.GetTextSize(widget->GetFont(), widget->GetTitle()).m_iWidth;

    if (iWidth <= 0)
    {
      iWidth = static_cast<int>(widget->GetTitle().size()) * 7;
    }

    return iGap + iWidth;
  }
}

namespace FGUI
{
  CContainer::CContainer()
  {
    m_strTitle = "";
    m_strTooltip = "";
    m_bScrollBarState = false;
    m_bDragScrollY = false;
    m_bDragScrollX = false;
    m_bIsOpened = false;
    m_bArranging = false;
    m_iNextSpawn = 0;
    m_eChildFlow = LAYOUT_FLOW::VERTICAL;
    m_uiKey = 0;
    m_anyFont = 0;
    m_iWidgetScrollOffset = 0;
    m_iWidgetScrollOffsetX = 0;
    m_iScrollStep = 36;
    m_fnctCallback = nullptr;
    m_bIsFocusingOnWidget = false;
    m_pParentWidget = nullptr;
    m_pFocusedWidget = nullptr;
    m_nCursorStyle = static_cast<int>(CURSOR_STYLE::ARROW);
    SetAnimationSupport(ANIMATION::FADE | ANIMATION::SCROLL | ANIMATION::SLIDE);
    SetAnimationType(ANIMATION::FADE | ANIMATION::SCROLL);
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

  int CContainer::ContentOrigin(bool horizontal)
  {
    if (!GetParentWidget())
    {
      return horizontal ? 0 : 8;
    }

    return horizontal ? 12 : 22;
  }

  int CContainer::ContentSpan(bool horizontal)
  {
    const int iOrigin = ContentOrigin(horizontal);
    int iInset = 16;

    if (!GetParentWidget())
    {
      iInset += horizontal ? 10 : 35;
    }

    const int iSize = horizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight;
    const int iSpan = iSize - iInset - iOrigin;

    return iSpan > 1 ? iSpan : 1;
  }

  int CContainer::MotionStep(bool horizontal)
  {
    if (Slides())
    {
      return ContentSpan(horizontal);
    }

    return m_iScrollStep;
  }

  bool CContainer::Slides()
  {
    return UsesAnimation(ANIMATION::SLIDE) && !UsesAnimation(ANIMATION::SCROLL);
  }

  void CContainer::SetChildFlow(FGUI::LAYOUT_FLOW flow)
  {
    m_eChildFlow = flow;
  }

  FGUI::LAYOUT_FLOW CContainer::FlowFor(const std::shared_ptr<FGUI::CWidgets> &widget)
  {
    if (widget && widget->HasFlow())
    {
      return widget->GetFlow();
    }

    // Group boxes tile across the parent. Every other widget follows the container flow.
    if (widget && widget->GetType() == static_cast<int>(WIDGET_TYPE::CONTAINER))
    {
      return LAYOUT_FLOW::HORIZONTAL;
    }

    return m_eChildFlow;
  }

  void CContainer::Arrange()
  {
    if (m_bArranging)
    {
      return;
    }

    m_bArranging = true;

    constexpr int kGap = 8;

    struct SItem
    {
      std::shared_ptr<FGUI::CWidgets> m_pWidget;
      bool m_bGroup;
      bool m_bRow;
    };

    std::vector<SItem> prgFixed;
    struct SPage
    {
      std::shared_ptr<FGUI::CWidgets> m_pMedium;
      int m_iPage;
      std::vector<SItem> m_prgItems;
    };
    std::vector<SPage> prgPages;
    struct SOrder
    {
      int m_iOrder;
      std::shared_ptr<FGUI::CWidgets> m_pWidget;
    };

    std::vector<SOrder> prgOrder;

    for (const std::shared_ptr<FGUI::CWidgets> &pWidget : m_prgpWidgets)
    {
      if (pWidget)
      {
        prgOrder.push_back({pWidget->m_iSpawnOrder, pWidget});
      }
    }

    std::stable_sort(prgOrder.begin(), prgOrder.end(), [](const SOrder &left, const SOrder &right) {
      return left.m_iOrder < right.m_iOrder;
    });

    for (const SOrder &entry : prgOrder)
    {
      const std::shared_ptr<FGUI::CWidgets> &pWidget = entry.m_pWidget;

      if (pWidget->IsManualPosition())
      {
        continue;
      }

      const FGUI::LAYOUT_FLOW eFlow = FlowFor(pWidget);
      const bool bGroup = pWidget->GetType() == static_cast<int>(WIDGET_TYPE::CONTAINER) && eFlow == LAYOUT_FLOW::HORIZONTAL;
      SItem item = {pWidget, bGroup, eFlow == LAYOUT_FLOW::HORIZONTAL && !bGroup};

      if (pWidget->GetMedium() && pWidget->m_iPage >= 0)
      {
        SPage *pPage = nullptr;

        for (SPage &page : prgPages)
        {
          if (page.m_pMedium == pWidget->GetMedium() && page.m_iPage == pWidget->m_iPage)
          {
            pPage = &page;
            break;
          }
        }

        if (!pPage)
        {
          prgPages.push_back({pWidget->GetMedium(), pWidget->m_iPage, {}});
          pPage = &prgPages.back();
        }

        pPage->m_prgItems.push_back(item);
      }
      else
      {
        prgFixed.push_back(item);
      }
    }

    auto TitleSpace = [](const std::shared_ptr<FGUI::CWidgets> &widget) {
      switch (widget->GetType())
      {
      case static_cast<int>(WIDGET_TYPE::COMBOBOX):
      case static_cast<int>(WIDGET_TYPE::MULTIBOX):
      case static_cast<int>(WIDGET_TYPE::TEXTBOX):
      case static_cast<int>(WIDGET_TYPE::KEYBINDER):
      case static_cast<int>(WIDGET_TYPE::LISTBOX):
      case static_cast<int>(WIDGET_TYPE::ITEMSELECTOR):
      case static_cast<int>(WIDGET_TYPE::SLIDER):
        break;
      default:
        return 0;
      }

      if (widget->GetTitle().empty())
      {
        return 0;
      }

      int iHeight = FGUI::RENDER.GetTextSize(widget->GetFont(), widget->GetTitle()).m_iHeight;

      if (iHeight <= 0)
      {
        iHeight = 16;
      }

      return iHeight + (widget->GetType() == static_cast<int>(WIDGET_TYPE::SLIDER) ? 12 : 6);
    };

    auto KeepsSize = [](int type) {
      switch (type)
      {
      case static_cast<int>(WIDGET_TYPE::CHECKBOX):
      case static_cast<int>(WIDGET_TYPE::COLORPICKER):
      case static_cast<int>(WIDGET_TYPE::LABEL):
        return true;
      default:
        return false;
      }
    };

    auto NaturalSize = [](const std::shared_ptr<FGUI::CWidgets> &widget) {
      FGUI::DIMENSION dmSize = widget->PreferredSize();

      if (dmSize.m_iWidth > 0 && dmSize.m_iHeight > 0)
      {
        return dmSize;
      }

      switch (widget->GetType())
      {
      case static_cast<int>(WIDGET_TYPE::SLIDER):
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 100;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 2;
        }
        break;
      case static_cast<int>(WIDGET_TYPE::BUTTON):
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 100;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 25;
        }
        break;
      case static_cast<int>(WIDGET_TYPE::CHECKBOX):
        dmSize = {16, 16};
        break;
      case static_cast<int>(WIDGET_TYPE::COLORPICKER):
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 20;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 16;
        }
        break;
      case static_cast<int>(WIDGET_TYPE::LISTBOX):
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 150;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 150;
        }
        break;
      case static_cast<int>(WIDGET_TYPE::TABPANEL):
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 110;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 25;
        }
        break;
      case static_cast<int>(WIDGET_TYPE::LABEL):
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 8;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 16;
        }
        break;
      default:
        if (dmSize.m_iWidth <= 0)
        {
          dmSize.m_iWidth = 150;
        }
        if (dmSize.m_iHeight <= 0)
        {
          dmSize.m_iHeight = 20;
        }
        break;
      }

      return dmSize;
    };

    auto PlaceStack = [&](const std::vector<SItem> &items, int x, int y, int width) {
      int iCursor = y;

      for (std::size_t iIndex = 0; iIndex < items.size(); ++iIndex)
      {
        if (iIndex > 0)
        {
          iCursor += kGap;
        }

        const std::shared_ptr<FGUI::CWidgets> &pWidget = items[iIndex].m_pWidget;
        iCursor += TitleSpace(pWidget);

        const FGUI::DIMENSION dmNatural = NaturalSize(pWidget);
        const int iType = pWidget->GetType();
        int iSlotWidth = dmNatural.m_iWidth + BesideTitle(pWidget);

        if (iType == static_cast<int>(WIDGET_TYPE::BUTTON) && !pWidget->HasSize())
        {
          iSlotWidth = width;
        }
        else if (iSlotWidth > width || iType == static_cast<int>(WIDGET_TYPE::COMBOBOX) || iType == static_cast<int>(WIDGET_TYPE::MULTIBOX) || iType == static_cast<int>(WIDGET_TYPE::TEXTBOX) || iType == static_cast<int>(WIDGET_TYPE::KEYBINDER) || iType == static_cast<int>(WIDGET_TYPE::SLIDER) || iType == static_cast<int>(WIDGET_TYPE::LISTBOX) || iType == static_cast<int>(WIDGET_TYPE::ITEMSELECTOR))
        {
          iSlotWidth = width;
        }

        if (!KeepsSize(iType))
        {
          pWidget->Resize(static_cast<unsigned int>(iSlotWidth), static_cast<unsigned int>(dmNatural.m_iHeight));
        }

        pWidget->Place(x, iCursor);
        iCursor += dmNatural.m_iHeight;
      }

      return iCursor - y;
    };

    auto MeasureStack = [&](const std::vector<SItem> &items) {
      int iHeight = 0;

      for (std::size_t iIndex = 0; iIndex < items.size(); ++iIndex)
      {
        if (iIndex > 0)
        {
          iHeight += kGap;
        }

        iHeight += TitleSpace(items[iIndex].m_pWidget) + NaturalSize(items[iIndex].m_pWidget).m_iHeight;
      }

      return iHeight;
    };

    auto PlaceRow = [&](const std::vector<SItem> &items, int x, int y, int width, bool place) {
      struct SCell
      {
        std::shared_ptr<FGUI::CWidgets> m_pWidget;
        int m_iWidth;
        int m_iHeight;
        int m_iTitle;
        bool m_bGrow;
      };

      std::vector<std::vector<SCell>> prgLines;
      std::vector<SCell> prgLine;
      int iLineWidth = 0;

      for (const SItem &item : items)
      {
        const FGUI::DIMENSION dmNatural = NaturalSize(item.m_pWidget);
        const bool bKeep = KeepsSize(item.m_pWidget->GetType());
        int iSlotWidth = dmNatural.m_iWidth + (bKeep ? BesideTitle(item.m_pWidget) : 0);

        // A title drawn beside the box is part of the row. If it still crosses the group, the group scrolls.
        if (!bKeep && iSlotWidth > width)
        {
          iSlotWidth = width;
        }

        if (iSlotWidth < 1)
        {
          iSlotWidth = 1;
        }

        const int iNeed = iSlotWidth + (prgLine.empty() ? 0 : kGap);

        if (!prgLine.empty() && iLineWidth + iNeed > width)
        {
          prgLines.push_back(prgLine);
          prgLine.clear();
          iLineWidth = 0;
        }

        if (!prgLine.empty())
        {
          iLineWidth += kGap;
        }

        prgLine.push_back({item.m_pWidget, iSlotWidth, dmNatural.m_iHeight, TitleSpace(item.m_pWidget), !bKeep});
        iLineWidth += iSlotWidth;
      }

      if (!prgLine.empty())
      {
        prgLines.push_back(prgLine);
      }

      for (std::vector<SCell> &prgCells : prgLines)
      {
        if (prgCells.size() == 1 && prgCells[0].m_pWidget->GetType() == static_cast<int>(WIDGET_TYPE::BUTTON) && !prgCells[0].m_pWidget->HasSize())
        {
          prgCells[0].m_iWidth = width;
          prgCells[0].m_bGrow = false;
        }
      }

      int iCursor = y;

      for (std::size_t iLine = 0; iLine < prgLines.size(); ++iLine)
      {
        if (iLine > 0)
        {
          iCursor += kGap;
        }

        std::vector<SCell> &prgCells = prgLines[iLine];
        int iUsed = 0;
        int iGrowers = 0;
        int iMaxTitle = 0;
        int iMaxHeight = 0;

        for (const SCell &cell : prgCells)
        {
          iUsed += cell.m_iWidth;

          if (cell.m_bGrow)
          {
            ++iGrowers;
          }

          iMaxTitle = std::max(iMaxTitle, cell.m_iTitle);
          iMaxHeight = std::max(iMaxHeight, cell.m_iHeight);
        }

        if (!prgCells.empty())
        {
          iUsed += kGap * (static_cast<int>(prgCells.size()) - 1);
        }

        int iExtra = width - iUsed;

        if (iExtra < 0)
        {
          iExtra = 0;
        }

        const int iShare = iGrowers > 0 ? iExtra / iGrowers : 0;
        int iRemainder = iGrowers > 0 ? iExtra - (iShare * iGrowers) : 0;
        int iCursorX = x;

        if (place)
        {
          for (SCell &cell : prgCells)
          {
            int iSlotWidth = cell.m_iWidth;

            if (cell.m_bGrow)
            {
              iSlotWidth += iShare;

              if (iRemainder > 0)
              {
                iSlotWidth += iRemainder;
                iRemainder = 0;
              }
            }

            if (!KeepsSize(cell.m_pWidget->GetType()))
            {
              cell.m_pWidget->Resize(static_cast<unsigned int>(iSlotWidth), static_cast<unsigned int>(cell.m_iHeight));
            }

            cell.m_pWidget->Place(iCursorX, iCursor + iMaxTitle);
            iCursorX += iSlotWidth + kGap;
          }
        }

        iCursor += iMaxTitle + iMaxHeight;
      }

      return iCursor - y;
    };

    auto PlaceGrid = [&](const std::vector<SItem> &items, int x, int y, int width, int height, bool place) {
      const int iCount = static_cast<int>(items.size());

      if (iCount <= 0)
      {
        return 0;
      }

      const int iColumns = std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(iCount)))));
      const int iRows = (iCount + iColumns - 1) / iColumns;
      const int iGapsX = iColumns > 1 ? kGap * (iColumns - 1) : 0;
      const int iGapsY = iRows > 1 ? kGap * (iRows - 1) : 0;
      int iCellWidth = (width - iGapsX) / iColumns;
      int iCellHeight = (height - iGapsY) / iRows;

      if (iCellWidth < 1)
      {
        iCellWidth = 1;
      }

      if (iCellHeight < 1)
      {
        iCellHeight = 1;
      }

      int iRemWidth = width - (iCellWidth * iColumns + iGapsX);
      int iRemHeight = height - (iCellHeight * iRows + iGapsY);

      if (iRemWidth < 0)
      {
        iRemWidth = 0;
      }

      if (iRemHeight < 0)
      {
        iRemHeight = 0;
      }

      if (place)
      {
        for (int iIndex = 0; iIndex < iCount; ++iIndex)
        {
          const int iColumn = iIndex % iColumns;
          const int iRow = iIndex / iColumns;
          const int iSlotWidth = iCellWidth + (iColumn == iColumns - 1 ? iRemWidth : 0);
          const int iSlotHeight = iCellHeight + (iRow == iRows - 1 ? iRemHeight : 0);

          items[static_cast<std::size_t>(iIndex)].m_pWidget->Resize(static_cast<unsigned int>(iSlotWidth), static_cast<unsigned int>(iSlotHeight));
          items[static_cast<std::size_t>(iIndex)].m_pWidget->Place(x + iColumn * (iCellWidth + kGap), y + iRow * (iCellHeight + kGap));
        }
      }

      return height;
    };

    auto Layout = [&](const std::vector<SItem> &items, int x, int y, int width, int height, bool fill) {
      if (items.empty())
      {
        return 0;
      }

      struct SRun
      {
        bool m_bGroup;
        bool m_bRow;
        std::vector<SItem> m_prgItems;
      };

      std::vector<SRun> prgRuns;

      for (const SItem &item : items)
      {
        if (prgRuns.empty() || prgRuns.back().m_bGroup != item.m_bGroup || prgRuns.back().m_bRow != item.m_bRow)
        {
          prgRuns.push_back({item.m_bGroup, item.m_bRow, {}});
        }

        prgRuns.back().m_prgItems.push_back(item);
      }

      int iFixed = prgRuns.size() > 1 ? kGap * (static_cast<int>(prgRuns.size()) - 1) : 0;
      int iFlex = 0;

      for (const SRun &run : prgRuns)
      {
        if (run.m_bGroup)
        {
          ++iFlex;
          continue;
        }

        iFixed += run.m_bRow ? PlaceRow(run.m_prgItems, x, y, width, false) : MeasureStack(run.m_prgItems);
      }

      const int iLeftover = std::max(0, height - iFixed);
      const int iShare = iFlex > 0 ? iLeftover / iFlex : 0;
      int iRemainder = iFlex > 0 ? iLeftover - (iShare * iFlex) : 0;
      int iCursor = y;

      for (std::size_t iRun = 0; iRun < prgRuns.size(); ++iRun)
      {
        if (iRun > 0)
        {
          iCursor += kGap;
        }

        const SRun &run = prgRuns[iRun];

        if (run.m_bGroup)
        {
          int iBlock = iShare;

          if (!fill)
          {
            const int iCount = static_cast<int>(run.m_prgItems.size());
            const int iColumns = std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(iCount)))));
            const int iRows = (iCount + iColumns - 1) / iColumns;
            iBlock = iRows * 160 + (iRows > 1 ? kGap * (iRows - 1) : 0);
          }
          else if (iRemainder > 0)
          {
            iBlock += iRemainder;
            iRemainder = 0;
          }

          PlaceGrid(run.m_prgItems, x, iCursor, width, std::max(1, iBlock), true);
          iCursor += std::max(1, iBlock);
        }
        else if (run.m_bRow)
        {
          iCursor += PlaceRow(run.m_prgItems, x, iCursor, width, true);
        }
        else
        {
          iCursor += PlaceStack(run.m_prgItems, x, iCursor, width);
        }
      }

      return iCursor - y;
    };

    const int iX = ContentOrigin(true);
    const int iY = ContentOrigin(false);
    const int iWidth = ContentSpan(true);
    const int iHeight = ContentSpan(false);
    const int iUsed = Layout(prgFixed, iX, iY, iWidth, iHeight, prgPages.empty());

    if (!prgPages.empty())
    {
      const int iPageY = iY + iUsed + (iUsed > 0 ? kGap : 0);
      const int iPageHeight = std::max(1, iHeight - (iPageY - iY));

      for (const SPage &page : prgPages)
      {
        Layout(page.m_prgItems, iX, iPageY, iWidth, iPageHeight, true);
      }
    }

    m_bArranging = false;
  }

  void CContainer::AddWidget(std::shared_ptr<FGUI::CWidgets> widget, bool padding)
  {
    if (!widget)
    {
      return;
    }

    // set the parent widget
    widget->SetParentWidget(shared_from_this());
    widget->m_iSpawnOrder = m_iNextSpawn++;

    // padding only stretches widgets the user placed by hand. Auto placement sizes the rest
    if (padding && widget->IsManualPosition())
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

      int iFar = horizontal ? pWidget->GetPosition().m_iX + pWidget->GetSize().m_iWidth : pWidget->GetPosition().m_iY + pWidget->GetSize().m_iHeight;

      if (horizontal)
      {
        iFar += BesideTitle(pWidget);
      }

      iEdge = std::max(iEdge, iFar);
    }

    return iEdge;
  }

  float CContainer::ThumbRange(bool horizontal)
  {
    const int iContent = ContentEdge(horizontal);
    const int iLimit = horizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight;
    int iInset = 16;

    if (!GetParentWidget())
    {
      iInset += horizontal ? 10 : 35;
    }

    return static_cast<float>(std::max(0, iContent + iInset - iLimit));
  }

  float CContainer::ScrollMax(bool horizontal)
  {
    if (m_bScrollBarState)
    {
      return 0.f;
    }

    return ThumbRange(horizontal);
  }

  void CContainer::ScrollBarMetrics(bool horizontal, FGUI::AREA &area, int &thumb, int &travel)
  {
    const bool bOther = ThumbRange(!horizontal) > 0.f;
    const FGUI::POINT ptOrigin = GetAbsolutePosition();
    const int iInset = bOther ? 24 : 12;
    const int iTrack = std::max(1, (horizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight) - iInset);

    if (horizontal)
    {
      area = {ptOrigin.m_iX + 6, ptOrigin.m_iY + m_dmSize.m_iHeight - 12, iTrack, 8};
    }
    else
    {
      area = {ptOrigin.m_iX + m_dmSize.m_iWidth - 12, ptOrigin.m_iY + 6, 8, iTrack};
    }

    const float flRange = ThumbRange(horizontal);
    const float flView = static_cast<float>(horizontal ? m_dmSize.m_iWidth : m_dmSize.m_iHeight);
    thumb = iTrack;

    if (flRange > 0.f)
    {
      thumb = static_cast<int>(iTrack * (flView / (flView + flRange)));
    }

    if (thumb < 24)
    {
      thumb = 24;
    }

    if (thumb > iTrack)
    {
      thumb = iTrack;
    }

    travel = std::max(1, iTrack - thumb);
  }

  bool CContainer::WidgetInView(const std::shared_ptr<FGUI::CWidgets> &widget)
  {
    if (!m_bScrollBarState || !widget)
    {
      return true;
    }

    const FGUI::POINT ptWidget = widget->GetAbsolutePosition();
    const FGUI::POINT ptOrigin = GetAbsolutePosition();
    const FGUI::DIMENSION dmWidget = widget->GetSize();

    return ptWidget.m_iX + dmWidget.m_iWidth > ptOrigin.m_iX && ptWidget.m_iX < ptOrigin.m_iX + m_dmSize.m_iWidth && ptWidget.m_iY + dmWidget.m_iHeight > ptOrigin.m_iY && ptWidget.m_iY < ptOrigin.m_iY + m_dmSize.m_iHeight;
  }

  void CContainer::DrawScrollBars()
  {
    if (!m_bScrollBarState || !GetParentWidget())
    {
      return;
    }

    for (int iAxis = 0; iAxis < 2; ++iAxis)
    {
      const bool bHorizontal = iAxis == 1;
      const float flRange = ThumbRange(bHorizontal);

      if (flRange <= 0.f)
      {
        continue;
      }

      FGUI::AREA arTrack = {};
      int iThumb = 0;
      int iTravel = 1;
      ScrollBarMetrics(bHorizontal, arTrack, iThumb, iTravel);

      const int iOffset = bHorizontal ? m_iWidgetScrollOffsetX : m_iWidgetScrollOffset;
      int iThumbPos = static_cast<int>((iTravel * static_cast<float>(iOffset)) / flRange);

      if (iThumbPos < 0)
      {
        iThumbPos = 0;
      }

      if (iThumbPos > iTravel)
      {
        iThumbPos = iTravel;
      }
      FGUI::RENDER.Rectangle(arTrack.m_iLeft, arTrack.m_iTop, arTrack.m_iRight, arTrack.m_iBottom, FGUI::STYLE.Track());
      FGUI::RENDER.Outline(arTrack.m_iLeft, arTrack.m_iTop, arTrack.m_iRight, arTrack.m_iBottom, FGUI::STYLE.Border());

      const int iThumbX = bHorizontal ? arTrack.m_iLeft + iThumbPos : arTrack.m_iLeft + 1;
      const int iThumbY = bHorizontal ? arTrack.m_iTop + 1 : arTrack.m_iTop + iThumbPos;
      const int iThumbW = bHorizontal ? iThumb : arTrack.m_iRight - 2;
      const int iThumbH = bHorizontal ? arTrack.m_iBottom - 2 : iThumb;
      const FGUI::COLOR clrHi = FGUI::STYLE.Accent();
      const FGUI::COLOR clrLo = {static_cast<std::uint8_t>(clrHi.m_ucRed * 0.55f), static_cast<std::uint8_t>(clrHi.m_ucGreen * 0.55f), static_cast<std::uint8_t>(clrHi.m_ucBlue * 0.55f), clrHi.m_ucAlpha};
      FGUI::RENDER.Gradient(iThumbX, iThumbY, iThumbW, iThumbH, clrHi, clrLo, bHorizontal);
      FGUI::RENDER.Outline(iThumbX, iThumbY, iThumbW, iThumbH, FGUI::STYLE.Hairline());
    }
  }

  int CContainer::BuildScrollCues(SScrollCue cues[4])
  {
    const float flMaxX = ScrollMax(true);
    const float flMaxY = ScrollMax(false);

    const bool bFading = m_pCueFade[0].Value() > 0.01f || m_pCueFade[1].Value() > 0.01f || m_pCueFade[2].Value() > 0.01f || m_pCueFade[3].Value() > 0.01f;

    if (flMaxX <= 0.f && flMaxY <= 0.f && !bFading)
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

    if (flMaxY > 0.f || m_pCueFade[0].Value() > 0.01f || m_pCueFade[1].Value() > 0.01f)
    {
      cues[iCount++] = {arPanel.m_iLeft, iTop, arPanel.m_iRight, kCue, false, false, m_pCueFade[0].Value(), bWindow ? 0 : iRadius, bWindow ? 0 : 1};
      cues[iCount++] = {arPanel.m_iLeft, arPanel.m_iTop + arPanel.m_iBottom - kCue, arPanel.m_iRight, kCue, true, false, m_pCueFade[1].Value(), iRadius, 2};
    }

    if (flMaxX > 0.f || m_pCueFade[2].Value() > 0.01f || m_pCueFade[3].Value() > 0.01f)
    {
      cues[iCount++] = {arPanel.m_iLeft, iTop, kCue, iHeight, false, true, m_pCueFade[2].Value(), iRadius, bWindow ? 5 : 6};
      cues[iCount++] = {arPanel.m_iLeft + arPanel.m_iRight - kCue, iTop, kCue, iHeight, true, true, m_pCueFade[3].Value(), iRadius, bWindow ? 8 : 7};
    }

    return iCount;
  }

  void CContainer::EaseCues()
  {
    const float flMaxY = ScrollMax(false);
    const float flMaxX = ScrollMax(true);
    const float flStep = static_cast<float>(m_iScrollStep);
    const float flTop = flMaxY > 0.f ? std::min(m_pScroll.Offset() / flStep, 1.f) : 0.f;
    const float flBottom = flMaxY > 0.f ? std::min((flMaxY - m_pScroll.Offset()) / flStep, 1.f) : 0.f;
    const float flLeft = flMaxX > 0.f ? std::min(m_pScrollX.Offset() / flStep, 1.f) : 0.f;
    const float flRight = flMaxX > 0.f ? std::min((flMaxX - m_pScrollX.Offset()) / flStep, 1.f) : 0.f;

    const bool bFade = UsesAnimation(ANIMATION::FADE);
    m_pCueFade[0].Toward(flTop, bFade);
    m_pCueFade[1].Toward(flBottom, bFade);
    m_pCueFade[2].Toward(flLeft, bFade);
    m_pCueFade[3].Toward(flRight, bFade);
  }

  bool CContainer::CursorOnScrollCue()
  {
    if (m_pFocusedWidget && FGUI::INPUT.IsCursorInArea(m_pFocusedWidget->InteractiveArea()))
    {
      return false;
    }

    SScrollCue prgCues[4] = {};
    const int iCount = BuildScrollCues(prgCues);

    for (int i = 0; i < iCount; ++i)
    {
      if (prgCues[i].m_flAmount <= 0.01f)
      {
        continue;
      }

      if (FGUI::INPUT.IsCursorInArea({prgCues[i].m_iX, prgCues[i].m_iY, prgCues[i].m_iWidth, prgCues[i].m_iHeight}))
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
      FGUI::COLOR clrTint = FGUI::CONFIG.m_clrWindow;
      clrTint.m_ucAlpha = 140;
      FGUI::RENDER.BlurredRectangle(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, clrTint);
      FGUI::RENDER.Outline(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, FGUI::STYLE.Border());
      FGUI::RENDER.Rectangle(arWidgetRegion.m_iLeft + 12, arWidgetRegion.m_iTop + 33, arWidgetRegion.m_iRight - 24, 2, FGUI::STYLE.Border());

      m_anyFont = FGUI::RENDER.BoldFont(m_anyFont);
      dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);

      if (m_strTitle.length() > 0)
      {
        const int iTitleW = dmTitleTextSize.m_iWidth + 16;
        const int iTitleH = dmTitleTextSize.m_iHeight + 4;
        const int iTitleX = arWidgetRegion.m_iLeft + (arWidgetRegion.m_iRight - iTitleW) / 2;
        const int iTitleY = arWidgetRegion.m_iTop + (33 - iTitleH) / 2;
        FGUI::RENDER.Rectangle(iTitleX, iTitleY, iTitleW, iTitleH, FGUI::STYLE.Surface());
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

      FGUI::COLOR clrTint = FGUI::CONFIG.m_clrGroup;
      clrTint.m_ucAlpha = 140;
      FGUI::RENDER.BlurredRectangle(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, clrTint);
      FGUI::COLOR clrShade = FGUI::CONFIG.m_clrGroup;
      clrShade.m_ucAlpha = 110;
      FGUI::RENDER.Rectangle(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, clrShade);
      FGUI::RENDER.Outline(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, FGUI::STYLE.Border());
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
    const bool bClipContent = m_bScrollBarState ? (ThumbRange(true) > 0.f || ThumbRange(false) > 0.f) : (ScrollMax(true) > 0.f || ScrollMax(false) > 0.f);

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
          if (WidgetInView(pWidgets))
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

      SScrollCue prgCues[4] = {};
      const int iCueCount = BuildScrollCues(prgCues);

      for (int iCue = 0; iCue < iCueCount; ++iCue)
      {
        FGUI::STYLE.ScrollCue(prgCues[iCue].m_iX, prgCues[iCue].m_iY, prgCues[iCue].m_iWidth, prgCues[iCue].m_iHeight, prgCues[iCue].m_bTowardEnd, prgCues[iCue].m_bHorizontal, prgCues[iCue].m_flAmount, prgCues[iCue].m_iRadius, prgCues[iCue].m_iCorners);
      }
    }

    DrawScrollBars();

    // The top fade covers the edge the title sits on, so the label is drawn after it.
    if (bGroup && m_strTitle.length() > 0)
    {
      const int iTitleX = arWidgetRegion.m_iLeft + 12;
      const int iTitleY = arWidgetRegion.m_iTop - (dmTitleTextSize.m_iHeight / 2);
      FGUI::RENDER.Rectangle(iTitleX - 6, iTitleY - 1, dmTitleTextSize.m_iWidth + 12, dmTitleTextSize.m_iHeight + 2, FGUI::STYLE.Surface());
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
          if (WidgetInView(pWidgetToSkip))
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
        const float flMaxY = ThumbRange(false);
        const float flMaxX = ThumbRange(true);
        FGUI::AREA arPanel = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
        FGUI::AREA arBarY = {};
        FGUI::AREA arBarX = {};
        int iThumbY = 0;
        int iThumbX = 0;
        int iTravelY = 1;
        int iTravelX = 1;
        ScrollBarMetrics(false, arBarY, iThumbY, iTravelY);
        ScrollBarMetrics(true, arBarX, iThumbX, iTravelX);

        if (flMaxY > 0.f && FGUI::INPUT.IsCursorInArea(arBarY))
        {
          SetCursor(CURSOR_STYLE::HAND);

          if (FGUI::INPUT.IsKeyPressed(MOUSE_1))
          {
            m_bDragScrollY = true;
          }
        }

        if (flMaxX > 0.f && FGUI::INPUT.IsCursorInArea(arBarX))
        {
          SetCursor(CURSOR_STYLE::HAND);

          if (FGUI::INPUT.IsKeyPressed(MOUSE_1))
          {
            m_bDragScrollX = true;
          }
        }

        if (m_bDragScrollY || m_bDragScrollX)
        {
          const FGUI::POINT ptCursorPosDelta = FGUI::INPUT.GetCursorPosDelta();

          if (FGUI::INPUT.IsKeyHeld(MOUSE_1) && !GetFocusedWidget())
          {
            if (m_bDragScrollY && flMaxY > 0.f)
            {
              m_pScroll.Follow(m_pScroll.Target() + ptCursorPosDelta.m_iY * (flMaxY / static_cast<float>(iTravelY)), flMaxY, true);
            }

            if (m_bDragScrollX && flMaxX > 0.f)
            {
              m_pScrollX.Follow(m_pScrollX.Target() + ptCursorPosDelta.m_iX * (flMaxX / static_cast<float>(iTravelX)), flMaxX, true);
            }
          }
          else
          {
            if (m_bDragScrollY)
            {
              m_pScroll.Retarget(m_pScroll.Target(), flMaxY);
            }

            if (m_bDragScrollX)
            {
              m_pScrollX.Retarget(m_pScrollX.Target(), flMaxX);
            }

            m_bDragScrollY = false;
            m_bDragScrollX = false;
          }
        }

        if ((flMaxX > 0.f || flMaxY > 0.f) && FGUI::INPUT.IsCursorInArea(arPanel) && !((flMaxY > 0.f && FGUI::INPUT.IsCursorInArea(arBarY)) || (flMaxX > 0.f && FGUI::INPUT.IsCursorInArea(arBarX))))
        {
          const int iWheel = FGUI::INPUT.ConsumeWheel();
          const bool bSideways = FGUI::INPUT.IsKeyHeld(KEY_LSHIFT) || FGUI::INPUT.IsKeyHeld(KEY_RSHIFT) || flMaxY <= 0.f;

          if (iWheel != 0)
          {
            if (bSideways && flMaxX > 0.f)
            {
              m_pScrollX.Nudge(static_cast<float>(-iWheel * MotionStep(true)), flMaxX);
            }
            else if (flMaxY > 0.f)
            {
              m_pScroll.Nudge(static_cast<float>(-iWheel * MotionStep(false)), flMaxY);
            }
          }
        }

        if (flMaxY <= 0.f)
        {
          m_pScroll.Snap(0.f, 0.f);
        }
        else if (m_pScroll.Target() > flMaxY)
        {
          m_pScroll.SetTarget(flMaxY, flMaxY);
        }

        if (flMaxX <= 0.f)
        {
          m_pScrollX.Snap(0.f, 0.f);
        }
        else if (m_pScrollX.Target() > flMaxX)
        {
          m_pScrollX.SetTarget(flMaxX, flMaxX);
        }

        m_pScroll.Update(true);
        m_pScrollX.Update(true);
        m_iWidgetScrollOffset = static_cast<int>(std::lround(m_pScroll.Offset()));
        m_iWidgetScrollOffsetX = static_cast<int>(std::lround(m_pScrollX.Offset()));
      }
    }

    Arrange();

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
          if (WidgetInView(pWidgetToSkip))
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
          if (WidgetInView(pWidgets))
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

    if (m_bScrollBarState && GetParentWidget())
    {
      FGUI::AREA arBarY = {};
      FGUI::AREA arBarX = {};
      int iThumb = 0;
      int iTravel = 1;

      if (ThumbRange(false) > 0.f)
      {
        ScrollBarMetrics(false, arBarY, iThumb, iTravel);

        if (FGUI::INPUT.IsCursorInArea(arBarY))
        {
          SetCursor(CURSOR_STYLE::HAND);
        }
      }

      if (ThumbRange(true) > 0.f)
      {
        ScrollBarMetrics(true, arBarX, iThumb, iTravel);

        if (FGUI::INPUT.IsCursorInArea(arBarX))
        {
          SetCursor(CURSOR_STYLE::HAND);
        }
      }
    }

    if (!m_bScrollBarState)
    {
      const bool bSlide = Slides();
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
            m_pScrollX.Nudge(static_cast<float>(-iWheel * MotionStep(true)), flMaxX);
          }
          else if (flMaxY > 0.f)
          {
            m_pScroll.Nudge(static_cast<float>(-iWheel * MotionStep(false)), flMaxY);
          }
        }

        SScrollCue prgCues[4] = {};
        const int iCueCount = BuildScrollCues(prgCues);

        for (int iCue = 0; iCue < iCueCount; ++iCue)
        {
          if (prgCues[iCue].m_flAmount <= 0.01f || !FGUI::INPUT.IsCursorInArea({prgCues[iCue].m_iX, prgCues[iCue].m_iY, prgCues[iCue].m_iWidth, prgCues[iCue].m_iHeight}))
          {
            continue;
          }

          SetCursor(CURSOR_STYLE::HAND);

          float flStep = 0.f;

          if (bSlide)
          {
            if (!FGUI::INPUT.IsKeyPressed(MOUSE_1))
            {
              break;
            }

            flStep = prgCues[iCue].m_bTowardEnd ? static_cast<float>(MotionStep(prgCues[iCue].m_bHorizontal)) : -static_cast<float>(MotionStep(prgCues[iCue].m_bHorizontal));
          }
          else
          {
            const int iSteps = m_pHold.Steps(FGUI::INPUT.IsKeyPressed(MOUSE_1), FGUI::INPUT.IsKeyHeld(MOUSE_1));

            if (iSteps == 0)
            {
              break;
            }

            flStep = static_cast<float>((prgCues[iCue].m_bTowardEnd ? iSteps : -iSteps) * MotionStep(prgCues[iCue].m_bHorizontal));
          }

          if (prgCues[iCue].m_bHorizontal)
          {
            m_pScrollX.Nudge(flStep, flMaxX);
          }
          else
          {
            m_pScroll.Nudge(flStep, flMaxY);
          }

          break;
        }
      }

      if (flMaxY <= 0.f)
      {
        m_pScroll.Snap(0.f, 0.f);
      }
      else if (m_pScroll.Target() > flMaxY)
      {
        m_pScroll.SetTarget(flMaxY, flMaxY);
      }

      if (flMaxX <= 0.f)
      {
        m_pScrollX.Snap(0.f, 0.f);
      }
      else if (m_pScrollX.Target() > flMaxX)
      {
        m_pScrollX.SetTarget(flMaxX, flMaxX);
      }

      m_pScroll.Update(true);
      m_pScrollX.Update(true);
      m_iWidgetScrollOffset = static_cast<int>(std::lround(m_pScroll.Offset()));
      m_iWidgetScrollOffsetX = static_cast<int>(std::lround(m_pScrollX.Offset()));
    }

    EaseCues();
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