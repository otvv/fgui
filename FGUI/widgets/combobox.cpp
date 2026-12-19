//
// FGUI - feature rich graphical user interface
//

// library includes
#include "combobox.hpp"
#include "container.hpp"
#include "../internal/dropdown.hpp"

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

    const FGUI::FONT drawFont = GetAlternativeFont();

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(drawFont, m_strTitle);

    FGUI::STYLE.FieldBox(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop, arWidgetRegion.m_iRight, arWidgetRegion.m_iBottom, status == FGUI::WIDGET_STATUS::HOVERED || m_bIsOpened);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 2, drawFont, FGUI::STYLE.Text(), m_strTitle);

    const std::string strSelectedEntry = m_ullSelectedEntry < m_prgpEntries.first.size() ? m_prgpEntries.first[m_ullSelectedEntry] : std::string();
    FGUI::DIMENSION dmEntryTextSize = FGUI::RENDER.GetTextSize(m_anyFont, strSelectedEntry);

    FGUI::RENDER.Text(arWidgetRegion.m_iLeft + 10, arWidgetRegion.m_iTop + (arWidgetRegion.m_iBottom / 2) - (dmEntryTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), strSelectedEntry);

    if (m_bIsOpened)
    {
      const Dropdown::Metrics metrics = Dropdown::Measure(static_cast<int>(m_prgpEntries.first.size()), m_iEntrySpacing, arWidgetRegion.m_iTop);
      Dropdown::DrawRows(arWidgetRegion.m_iLeft, arWidgetRegion.m_iRight, m_iEntrySpacing, m_pScroll.Offset(), m_anyFont, m_prgpEntries.first, metrics, [&](int index, const FGUI::AREA &row) {
        return FGUI::INPUT.IsCursorInArea(row) || m_ullSelectedEntry == static_cast<std::size_t>(index);
      });
      Dropdown::DrawCues(arWidgetRegion.m_iLeft, arWidgetRegion.m_iRight, metrics, m_pFadeTop.Value(), m_pFadeBottom.Value());
    }

    // combobox dropdown arrow body
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 8, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 1, 8, 1, FGUI::STYLE.TextMuted());
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 7, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 2, 6, 1, FGUI::STYLE.TextMuted());
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 6, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 3, 4, 1, FGUI::STYLE.TextMuted());
    FGUI::RENDER.Rectangle((arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight - 10) - 5, arWidgetRegion.m_iTop + ((arWidgetRegion.m_iBottom / 2) - 3) + 4, 2, 1, FGUI::STYLE.TextMuted());
  }

  void CComboBox::Update()
  {
    Dropdown::Update(m_bIsOpened, m_dmSize, m_iCustomHeight, 1, m_iEntrySpacing, static_cast<int>(m_prgpEntries.first.size()), m_pScroll, m_pHold, m_pFadeTop, m_pFadeBottom, UsesAnimation(ANIMATION::FADE), UsesAnimation(ANIMATION::SCROLL), shared_from_this());

    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget() != shared_from_this())
      {
        m_bIsOpened = false;
      }
    }
  }

  bool CComboBox::RetainsFocus() const
  {
    return m_bIsOpened;
  }

  bool CComboBox::HasOpenDropdown() const
  {
    return m_bIsOpened;
  }

  void CComboBox::OnFocusLost()
  {
    m_bIsOpened = false;
    m_dmSize.m_iHeight = m_iCustomHeight;
    m_pScroll.Snap(0.f, 0.f);
    InvalidateLayout();
  }

  void CComboBox::Input()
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
      m_ullSelectedEntry = static_cast<std::size_t>(iHit);
      if (m_fnctCallback)
      {
        m_fnctCallback();
      }
      m_bIsOpened = false;
      return;
    }

    if (Dropdown::OnScrollCue(GetAbsolutePosition().m_iX, m_dmSize.m_iWidth, metrics, m_pScroll.Target()))
    {
      return;
    }
  }

  void CComboBox::Save(nlohmann::json &module)
  {
    module[ConfigKey()] = m_ullSelectedEntry;
  }

  void CComboBox::Load(nlohmann::json &module)
  {
    const std::string key = ConfigKey();
    if (module.contains(key))
    {
      m_ullSelectedEntry = module[key];
    }
  }

  void CComboBox::Tooltip()
  {
    if (!m_bIsOpened)
    {
      CWidgets::Tooltip();
    }
  }

} // namespace FGUI