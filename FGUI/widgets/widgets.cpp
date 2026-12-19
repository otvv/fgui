//
// FGUI - feature rich graphical user interface
//

// library includes
#include "widgets.hpp"
#include "checkbox.hpp"
#include "combobox.hpp"
#include "container.hpp"
#include "itemselector.hpp"
#include "listbox.hpp"
#include "slider.hpp"
#include "tabpanel.hpp"

#include <algorithm>

namespace FGUI
{
  CWidgets::CWidgets()
  {
    m_nFlags = 0;
    m_nType = 0;
    m_iPage = -1;
    m_iSpawnOrder = 0;
    m_bManualPosition = false;
    m_bManualSize = false;
    m_bFlowSet = false;
    m_bHasPreferred = false;
    m_nAnimationSupport = static_cast<int>(ANIMATION::NONE);
    m_nAnimation = static_cast<int>(ANIMATION::NONE);
    m_eFlow = LAYOUT_FLOW::VERTICAL;
    m_dmPreferred = {0, 0};
    m_pParentWidget = nullptr;
    m_pMediumWidget = nullptr;
    m_anyFont = 0;
    m_anyAlternativeFont = 0;
    m_uiFontSize = 12;
    m_bFontBold = false;
    m_iFontFlags = static_cast<int>(FONT_FLAG::NONE);
    m_dmSize = {0, 0};
    m_ptPosition = {0, 0};
  }

  void CWidgets::SetAnimationType(FGUI::ANIMATION type)
  {
    m_nAnimation = static_cast<int>(type);
  }

  void CWidgets::SetAnimationSpeed(int milliseconds)
  {
    ANIM.SetSpeed(milliseconds);
  }

  void CWidgets::SetAnimationEase(bool enabled)
  {
    ANIM.SetEase(enabled);
  }

  bool CWidgets::UsesAnimation(FGUI::ANIMATION type)
  {
    if (!(m_nAnimationSupport & static_cast<int>(type)))
    {
      return false;
    }

    const bool bGroup = m_nType == static_cast<int>(WIDGET_TYPE::CONTAINER) && m_pParentWidget;

    if (type == ANIMATION::FADE && bGroup)
    {
      return true;
    }

    if (m_nAnimation & static_cast<int>(type))
    {
      return true;
    }

    return false;
  }

  void CWidgets::SetAnimationSupport(FGUI::ANIMATION type)
  {
    m_nAnimationSupport = static_cast<int>(type);
  }

  void CWidgets::SetPosition(unsigned int x, unsigned int y)
  {
    m_ptPosition.m_iX = x;
    m_ptPosition.m_iY = y;
    m_bManualPosition = true;
    InvalidateLayout();
  }

  bool CWidgets::IsManualPosition()
  {
    return m_bManualPosition;
  }

  void CWidgets::SetFlow(FGUI::LAYOUT_FLOW flow)
  {
    m_eFlow = flow;
    m_bFlowSet = true;
    InvalidateLayout();
  }

  FGUI::LAYOUT_FLOW CWidgets::GetFlow()
  {
    return m_eFlow;
  }

  bool CWidgets::HasFlow()
  {
    return m_bFlowSet;
  }

  void CWidgets::Place(int x, int y)
  {
    m_ptPosition.m_iX = x > 0 ? x : 0;
    m_ptPosition.m_iY = y > 0 ? y : 0;
  }

  void CWidgets::Resize(unsigned int width, unsigned int height)
  {
    m_dmSize.m_iWidth = width;
    m_dmSize.m_iHeight = height;
  }

  FGUI::DIMENSION CWidgets::PreferredSize()
  {
    if (!m_bHasPreferred)
    {
      if (m_dmSize.m_iWidth <= 0 && m_dmSize.m_iHeight <= 0)
      {
        return m_dmSize;
      }

      m_dmPreferred = m_dmSize;
      m_bHasPreferred = true;
    }

    return m_dmPreferred;
  }

  FGUI::POINT CWidgets::GetPosition()
  {
    return m_ptPosition;
  }

  FGUI::POINT CWidgets::GetAbsolutePosition()
  {
    FGUI::POINT ptMutablePosition = {0, 0};

    if (!m_pParentWidget)
    {
      return m_ptPosition;
    }

    const FGUI::POINT ptParent = m_pParentWidget->GetAbsolutePosition();
    ptMutablePosition = {m_ptPosition.m_iX + ptParent.m_iX, m_ptPosition.m_iY + ptParent.m_iY};

    // scrollbar movement
    if (m_pParentWidget->GetType() == static_cast<int>(WIDGET_TYPE::CONTAINER))
    {
      const auto pContainer = std::static_pointer_cast<FGUI::CContainer>(m_pParentWidget);
      ptMutablePosition.m_iX -= pContainer->GetScrollOffsetX();
      ptMutablePosition.m_iY -= pContainer->GetScrollOffset();
    }

    if (m_pParentWidget == GetWindowContainer())
    {
      ptMutablePosition.m_iX += 10;
      ptMutablePosition.m_iY += kWindowHeader;
    }

    return ptMutablePosition;
  }

  void CWidgets::SetSize(unsigned int width, unsigned int height)
  {
    const bool bChanged = m_dmSize.m_iWidth != static_cast<int>(width) || m_dmSize.m_iHeight != static_cast<int>(height);
    m_dmSize.m_iWidth = width;
    m_dmSize.m_iHeight = height;
    m_dmPreferred = m_dmSize;
    m_bHasPreferred = true;
    m_bManualSize = true;
    if (bChanged)
    {
      InvalidateLayout();
    }
  }

  void CWidgets::SetSize(FGUI::DIMENSION size)
  {
    SetSize(size.m_iWidth, size.m_iHeight);
  }

  FGUI::DIMENSION CWidgets::GetSize()
  {
    return m_dmSize;
  }

  bool CWidgets::HasSize()
  {
    return m_bManualSize;
  }

  void CWidgets::SetTitle(std::string title)
  {
    m_strTitle = title;
  }

  std::string CWidgets::GetTitle()
  {
    return m_strTitle;
  }

  void CWidgets::SetTooltip(std::string tooltip)
  {
    m_strTooltip = tooltip;
  }

  std::string CWidgets::ConfigKey(std::string name)
  {
    std::replace(name.begin(), name.end(), ' ', '_');
    return name;
  }

  std::string CWidgets::ConfigKey() const
  {
    return ConfigKey(m_strTitle);
  }

  void CWidgets::Tooltip()
  {
    if (m_strTooltip.length() <= 1)
    {
      return;
    }

    FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);
    FGUI::AREA arTooltipRegion = {(FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10)};

    FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
    FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
                      arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
  }

  void CWidgets::SetFlags(int flags)
  {
    m_nFlags = flags;
  }

  bool CWidgets::GetFlags(FGUI::WIDGET_FLAG flags)
  {
    if (m_nFlags & static_cast<int>(flags))
    {
      return true;
    }

    return false;
  }

  int CWidgets::GetFlagMask() const
  {
    return m_nFlags;
  }

  bool CWidgets::IsUnlocked()
  {
    // if the widget doesn't have a medium or we have an invalid page keep it unlocked
    if (!m_pMediumWidget || m_iPage < 0)
    {
      return true;
    }

    // otherwise, it will lock them until certain conditions are met
    switch (m_pMediumWidget->GetType())
    {
    case static_cast<int>(WIDGET_TYPE::LISTBOX):
    {
      return std::reinterpret_pointer_cast<FGUI::CListBox>(m_pMediumWidget)->GetIndex() == static_cast<std::size_t>(m_iPage);
    }
    case static_cast<int>(WIDGET_TYPE::CHECKBOX):
    {
      return std::reinterpret_pointer_cast<FGUI::CCheckBox>(m_pMediumWidget)->GetState() == static_cast<bool>(m_iPage);
    }
    case static_cast<int>(WIDGET_TYPE::SLIDER):
    {
      return std::reinterpret_pointer_cast<FGUI::CSlider>(m_pMediumWidget)->GetValue() == static_cast<float>(m_iPage);
    }
    case static_cast<int>(WIDGET_TYPE::COMBOBOX):
    {
      return std::reinterpret_pointer_cast<FGUI::CComboBox>(m_pMediumWidget)->GetIndex() == static_cast<std::size_t>(m_iPage);
    }
    case static_cast<int>(WIDGET_TYPE::TABPANEL):
    {
      return std::reinterpret_pointer_cast<FGUI::CTabPanel>(m_pMediumWidget)->GetIndex() == static_cast<std::size_t>(m_iPage);
    }
    case static_cast<int>(WIDGET_TYPE::ITEMSELECTOR):
    {
      return std::reinterpret_pointer_cast<FGUI::CItemSelector>(m_pMediumWidget)->GetIndex() == static_cast<std::size_t>(m_iPage);
    }
    }

    return false;
  }

  void CWidgets::SetMedium(std::shared_ptr<FGUI::CWidgets> medium, int page)
  {
    m_pMediumWidget = medium;
    m_iPage = page;
  }

  std::shared_ptr<FGUI::CWidgets> CWidgets::GetMedium()
  {
    return m_pMediumWidget;
  }

  int CWidgets::GetType()
  {
    return m_nType;
  }

  void CWidgets::SetFont(std::string family, unsigned int size, bool bold)
  {
    SetFont(std::move(family), size, static_cast<int>(FONT_FLAG::NONE), bold);
  }

  void CWidgets::SetFont(std::string family, unsigned int size, int flags, bool bold)
  {
    m_strFontFamily = std::move(family);
    m_uiFontSize = size;
    m_bFontBold = bold;
    m_iFontFlags = flags;
    m_anyAlternativeFont = 0;
    FGUI::RENDER.CreateFont(m_anyFont, m_strFontFamily, static_cast<int>(m_uiFontSize), m_bFontBold, m_iFontFlags);
  }

  void CWidgets::SetFont(FGUI::WIDGET_FONT font)
  {
    SetFont(font.m_strFamily, static_cast<unsigned int>(font.m_iSize), font.m_nFlags, font.m_bBold);
  }

  FONT CWidgets::GetAlternativeFont()
  {
    if (m_bFontBold || m_strFontFamily.empty())
    {
      return m_anyFont;
    }

    if (m_anyAlternativeFont == 0)
    {
      FGUI::RENDER.CreateFont(m_anyAlternativeFont, m_strFontFamily, static_cast<int>(m_uiFontSize), true, m_iFontFlags);
    }

    return m_anyAlternativeFont != 0 ? m_anyAlternativeFont : m_anyFont;
  }

  FGUI::FONT CWidgets::GetFont()
  {
    return m_anyFont;
  }

  std::shared_ptr<FGUI::CWidgets> CWidgets::GetWindowContainer()
  {
    std::shared_ptr<FGUI::CWidgets> pCurrentContainer = shared_from_this();

    if (pCurrentContainer)
    {
      while (pCurrentContainer->m_pParentWidget)
      {
        pCurrentContainer = pCurrentContainer->m_pParentWidget;
      }
    }

    return pCurrentContainer;
  }

  void CWidgets::SetParentWidget(std::shared_ptr<FGUI::CWidgets> parent)
  {
    m_pParentWidget = parent;
  }

  std::shared_ptr<FGUI::CWidgets> CWidgets::GetParentWidget()
  {
    return m_pParentWidget;
  }

  void CWidgets::InvalidateLayout()
  {
    if (const auto pContainer = GetParentContainer())
    {
      pContainer->InvalidateLayout();
    }
  }

  FGUI::AREA CWidgets::InteractiveArea()
  {
    const FGUI::POINT ptPosition = GetAbsolutePosition();
    return {ptPosition.m_iX, ptPosition.m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
  }

  bool CWidgets::RetainsFocus() const
  {
    return false;
  }

  bool CWidgets::HasOpenDropdown() const
  {
    return false;
  }

  void CWidgets::OnFocusLost()
  {
  }

  std::shared_ptr<FGUI::CContainer> CWidgets::GetParentContainer()
  {
    return std::as_const(*this).GetParentContainer();
  }

  std::shared_ptr<FGUI::CContainer> CWidgets::GetParentContainer() const
  {
    if (!m_pParentWidget || m_pParentWidget->GetType() != static_cast<int>(WIDGET_TYPE::CONTAINER))
    {
      return nullptr;
    }

    return std::static_pointer_cast<FGUI::CContainer>(m_pParentWidget);
  }

} // namespace FGUI