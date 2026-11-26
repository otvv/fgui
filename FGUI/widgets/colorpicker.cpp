//
// FGUI - feature rich graphical user interface
//

// library includes
#include "colorpicker.hpp"
#include "container.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

namespace FGUI
{
  constexpr std::size_t kMaxRecentColors = 8;
  constexpr int kSwatch = 12;
  constexpr int kSwatchGap = 3;
  CColorPicker::CColorPicker()
  {
    m_strTitle = "";
    m_bIsOpened = false;
    m_bDragField = false;
    m_bDragHue = false;
    m_bAdjusted = false;
    m_dmSize = {20, 16};
    m_clrDefault = {1, 1, 1};
    m_flHue = 0.f;
    m_flSaturation = 0.f;
    m_flValue = 1.f;
    m_anyFont = 0;
    m_uiPixelation = 2;
    m_strTooltip = "";
    m_nType = static_cast<int>(WIDGET_TYPE::COLORPICKER);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::FOCUSABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CColorPicker::SetColor(FGUI::COLOR color)
  {
    m_clrDefault = color;
    SyncFromColor();
    SyncHexField();
  }

  FGUI::COLOR CColorPicker::GetColor()
  {
    return m_clrDefault;
  }

  void CColorPicker::SetPixelation(unsigned int pixelation)
  {
    m_uiPixelation = std::max(1u, pixelation);
  }

  unsigned int CColorPicker::GetPixelation()
  {
    return m_uiPixelation;
  }

  CColorPicker::SPopup_t CColorPicker::Popup() const
  {
    const FGUI::POINT ptOrigin = const_cast<CColorPicker *>(this)->GetAbsolutePosition();
    constexpr int iPad = 8;
    constexpr int iFieldWidth = 112;
    constexpr int iFieldHeight = 88;
    constexpr int iHueWidth = 12;
    constexpr int iGap = 6;

    SPopup_t popup = {};
    popup.m_arPanel = {ptOrigin.m_iX + m_dmSize.m_iWidth + 8, ptOrigin.m_iY, iPad + iFieldWidth + iGap + iHueWidth + iPad, iPad + iFieldHeight + 8 + 20 + 8 + 14 + iPad};
    popup.m_arField = {popup.m_arPanel.m_iLeft + iPad, popup.m_arPanel.m_iTop + iPad, iFieldWidth, iFieldHeight};
    popup.m_arHue = {popup.m_arField.m_iLeft + iFieldWidth + iGap, popup.m_arField.m_iTop, iHueWidth, iFieldHeight};
    popup.m_arHex = {popup.m_arField.m_iLeft + 32, popup.m_arField.m_iTop + iFieldHeight + 8, (popup.m_arHue.m_iLeft + iHueWidth) - (popup.m_arField.m_iLeft + 32), 20};
    popup.m_arSwatches = {popup.m_arField.m_iLeft, popup.m_arHex.m_iTop + 20 + 8, (popup.m_arHue.m_iLeft + iHueWidth) - popup.m_arField.m_iLeft, 14};
    return popup;
  }

  void CColorPicker::EnsureHex()
  {
    if (m_pHex)
    {
      return;
    }

    m_pHex = std::make_shared<FGUI::CTextBox>();
    m_pHex->SetTitle("");
    m_pHex->SetLength(7);
    m_pHex->SetStyle(FGUI::TEXTBOX_STYLE::UPPERCASE);
    m_pHex->SetFont("Tahoma", 12, 0, true);
    m_pHex->SetText(HexString());
    m_pHex->SetParentWidget(shared_from_this());
  }

  void CColorPicker::SyncFromColor()
  {
    const float flRed = m_clrDefault.m_ucRed / 255.f;
    const float flGreen = m_clrDefault.m_ucGreen / 255.f;
    const float flBlue = m_clrDefault.m_ucBlue / 255.f;
    const float flMax = std::max(flRed, std::max(flGreen, flBlue));
    const float flMin = std::min(flRed, std::min(flGreen, flBlue));

    m_flHue = FGUI::COLOR::GetHue(m_clrDefault);
    m_flValue = flMax;
    m_flSaturation = flMax <= 0.f ? 0.f : (flMax - flMin) / flMax;
  }

  void CColorPicker::ApplyHSB()
  {
    const FGUI::COLOR clrNext = FGUI::COLOR::HSBToRGB(m_flHue, m_flSaturation, m_flValue, m_clrDefault.m_ucAlpha);
    m_clrDefault.m_ucRed = clrNext.m_ucRed;
    m_clrDefault.m_ucGreen = clrNext.m_ucGreen;
    m_clrDefault.m_ucBlue = clrNext.m_ucBlue;
  }

  std::string CColorPicker::HexString() const
  {
    char szHex[8] = {};
    std::snprintf(szHex, sizeof(szHex), "#%02X%02X%02X", m_clrDefault.m_ucRed, m_clrDefault.m_ucGreen, m_clrDefault.m_ucBlue);
    return szHex;
  }

  bool CColorPicker::ParseHex(const std::string &text, FGUI::COLOR &color) const
  {
    std::string strDigits;
    strDigits.reserve(text.size());

    for (unsigned char character : text)
    {
      if (character == '#')
      {
        continue;
      }

      if (!std::isxdigit(character))
      {
        return false;
      }

      strDigits.push_back(static_cast<char>(character));
    }

    if (strDigits.size() == 3)
    {
      strDigits = {strDigits[0], strDigits[0], strDigits[1], strDigits[1], strDigits[2], strDigits[2]};
    }

    if (strDigits.size() != 6)
    {
      return false;
    }

    unsigned int uiRed = 0;
    unsigned int uiGreen = 0;
    unsigned int uiBlue = 0;
    if (std::sscanf(strDigits.c_str(), "%02x%02x%02x", &uiRed, &uiGreen, &uiBlue) != 3)
    {
      return false;
    }

    color = {static_cast<std::uint8_t>(uiRed), static_cast<std::uint8_t>(uiGreen), static_cast<std::uint8_t>(uiBlue), m_clrDefault.m_ucAlpha};
    return true;
  }

  void CColorPicker::SyncHexField()
  {
    if (!m_pHex || m_pHex->IsEditing())
    {
      return;
    }

    const std::string strHex = HexString();
    if (m_pHex->GetText() != strHex)
    {
      m_pHex->SetText(strHex);
    }
  }

  void CColorPicker::CommitHex()
  {
    if (!m_pHex)
    {
      return;
    }

    FGUI::COLOR clrParsed = m_clrDefault;
    if (ParseHex(m_pHex->GetText(), clrParsed))
    {
      m_clrDefault = clrParsed;
      SyncFromColor();
      RememberColor(m_clrDefault);
    }

    m_pHex->SetText(HexString());
  }

  void CColorPicker::RememberColor(FGUI::COLOR color)
  {
    const auto fnSame = [&](const FGUI::COLOR &stored)
    {
      return stored.m_ucRed == color.m_ucRed && stored.m_ucGreen == color.m_ucGreen && stored.m_ucBlue == color.m_ucBlue;
    };

    m_vHistory.erase(std::remove_if(m_vHistory.begin(), m_vHistory.end(), fnSame), m_vHistory.end());
    m_vHistory.insert(m_vHistory.begin(), color);

    if (m_vHistory.size() > kMaxRecentColors)
    {
      m_vHistory.resize(kMaxRecentColors);
    }
  }

  FGUI::AREA CColorPicker::InteractiveArea()
  {
    const FGUI::POINT ptOrigin = GetAbsolutePosition();
    FGUI::AREA arSwatch = {ptOrigin.m_iX, ptOrigin.m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    if (!m_bIsOpened)
    {
      return arSwatch;
    }

    const SPopup_t popup = Popup();
    const int iLeft = std::min(arSwatch.m_iLeft, popup.m_arPanel.m_iLeft);
    const int iTop = std::min(arSwatch.m_iTop, popup.m_arPanel.m_iTop);
    const int iRight = std::max(arSwatch.m_iLeft + arSwatch.m_iRight, popup.m_arPanel.m_iLeft + popup.m_arPanel.m_iRight);
    const int iBottom = std::max(arSwatch.m_iTop + arSwatch.m_iBottom, popup.m_arPanel.m_iTop + popup.m_arPanel.m_iBottom);
    return {iLeft, iTop, iRight - iLeft, iBottom - iTop};
  }

  void CColorPicker::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    const bool hot = status == FGUI::WIDGET_STATUS::HOVERED;

    if (m_strTitle.length() > 0)
    {
      FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);
      FGUI::RENDER.Text(arWidgetRegion.m_iLeft + m_dmSize.m_iWidth + 8, arWidgetRegion.m_iTop + (m_dmSize.m_iHeight / 2) - (dmTitleTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTitle);
    }

    // color picker button body
    FGUI::STYLE.DropShadow(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop + 2, m_dmSize.m_iWidth, m_dmSize.m_iHeight - 2, 4, 4);
    FGUI::RENDER.RoundedRectangle(arWidgetRegion.m_iLeft, arWidgetRegion.m_iTop + 2, m_dmSize.m_iWidth, m_dmSize.m_iHeight - 2, 4, hot ? FGUI::STYLE.Accent() : FGUI::STYLE.Border());
    FGUI::RENDER.RoundedRectangle(arWidgetRegion.m_iLeft + 1, arWidgetRegion.m_iTop + 3, m_dmSize.m_iWidth - 2, m_dmSize.m_iHeight - 4, 3, m_clrDefault, false, true);

    if (m_bIsOpened)
    {
      EnsureHex();

      const SPopup_t popup = Popup();
      FGUI::STYLE.Panel(popup.m_arPanel.m_iLeft, popup.m_arPanel.m_iTop, popup.m_arPanel.m_iRight, popup.m_arPanel.m_iBottom, 10, false);

      const unsigned int uiPixel = std::max(1u, GetPixelation());
      const int iFieldWidth = std::max(1, popup.m_arField.m_iRight);
      const int iFieldHeight = std::max(1, popup.m_arField.m_iBottom);

      for (int iY = 0; iY < iFieldHeight; iY += static_cast<int>(uiPixel))
      {
        const int iCellHeight = std::min(static_cast<int>(uiPixel), iFieldHeight - iY);
        const float flValue = 1.f - (static_cast<float>(iY) / static_cast<float>(iFieldHeight));

        for (int iX = 0; iX < iFieldWidth; iX += static_cast<int>(uiPixel))
        {
          const int iCellWidth = std::min(static_cast<int>(uiPixel), iFieldWidth - iX);
          const float flSaturation = static_cast<float>(iX) / static_cast<float>(iFieldWidth);
          const FGUI::COLOR clrCell = FGUI::COLOR::HSBToRGB(m_flHue, flSaturation, flValue);

          FGUI::RENDER.Rectangle(popup.m_arField.m_iLeft + iX, popup.m_arField.m_iTop + iY, iCellWidth, iCellHeight, clrCell);
        }
      }

      FGUI::RENDER.Outline(popup.m_arField.m_iLeft, popup.m_arField.m_iTop, popup.m_arField.m_iRight, popup.m_arField.m_iBottom, FGUI::STYLE.Border());

      for (int iY = 0; iY < popup.m_arHue.m_iBottom; iY += static_cast<int>(uiPixel))
      {
        const int iCellHeight = std::min(static_cast<int>(uiPixel), popup.m_arHue.m_iBottom - iY);
        const FGUI::COLOR clrHue = FGUI::COLOR::HSBToRGB(static_cast<float>(iY) / static_cast<float>(popup.m_arHue.m_iBottom), 1.f, 1.f);
        FGUI::RENDER.Rectangle(popup.m_arHue.m_iLeft, popup.m_arHue.m_iTop + iY, popup.m_arHue.m_iRight, iCellHeight, clrHue);
      }

      FGUI::RENDER.Outline(popup.m_arHue.m_iLeft, popup.m_arHue.m_iTop, popup.m_arHue.m_iRight, popup.m_arHue.m_iBottom, FGUI::STYLE.Border());

      const int iMarkerX = popup.m_arField.m_iLeft + static_cast<int>(m_flSaturation * iFieldWidth);
      const int iMarkerY = popup.m_arField.m_iTop + static_cast<int>((1.f - m_flValue) * iFieldHeight);
      FGUI::RENDER.RoundedRectangle(iMarkerX - 5, iMarkerY - 5, 10, 10, 5, FGUI::STYLE.Text());
      FGUI::RENDER.RoundedRectangle(iMarkerX - 3, iMarkerY - 3, 6, 6, 3, m_clrDefault);

      const int iHueY = popup.m_arHue.m_iTop + static_cast<int>(m_flHue * popup.m_arHue.m_iBottom);
      FGUI::RENDER.RoundedRectangle(popup.m_arHue.m_iLeft - 1, iHueY - 3, popup.m_arHue.m_iRight + 2, 6, 2, FGUI::STYLE.Text());

      FGUI::RENDER.Text(popup.m_arField.m_iLeft, popup.m_arHex.m_iTop + 3, m_anyFont, m_clrDefault, "HEX");

      const FGUI::POINT ptOrigin = GetAbsolutePosition();
      m_pHex->SetPosition(popup.m_arHex.m_iLeft - ptOrigin.m_iX, popup.m_arHex.m_iTop - ptOrigin.m_iY);
      m_pHex->SetSize(popup.m_arHex.m_iRight, popup.m_arHex.m_iBottom);
      m_pHex->Geometry(FGUI::INPUT.IsCursorInArea(popup.m_arHex) ? FGUI::WIDGET_STATUS::HOVERED : FGUI::WIDGET_STATUS::NONE);

      for (std::size_t i = 0; i < m_vHistory.size(); ++i)
      {
        const int iX = popup.m_arSwatches.m_iLeft + static_cast<int>(i) * (kSwatch + kSwatchGap);
        FGUI::RENDER.RoundedRectangle(iX, popup.m_arSwatches.m_iTop, kSwatch, kSwatch, 2, FGUI::STYLE.Border());
        FGUI::RENDER.RoundedRectangle(iX + 1, popup.m_arSwatches.m_iTop + 1, kSwatch - 2, kSwatch - 2, 2, m_vHistory[i]);
      }
    }

    IGNORE_ARGS(status);
  }

  void CColorPicker::Update()
  {
    m_dmSize = {20, 15}; // this is required to keep the widget from being padded on groupboxes

    const auto pContainer = GetParentContainer();

    if (!m_bIsOpened)
    {
      if (pContainer && pContainer->GetFocusedWidget() == shared_from_this())
      {
        pContainer->SetFocusedWidget(nullptr);
      }
      return;
    }

    EnsureHex();

    if (m_vHistory.empty())
    {
      RememberColor(m_clrDefault);
    }

    const SPopup_t popup = Popup();
    const FGUI::POINT ptOrigin = GetAbsolutePosition();
    const FGUI::AREA arSwatch = {ptOrigin.m_iX, ptOrigin.m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};
    const FGUI::POINT ptCursor = FGUI::INPUT.GetCursorPos();
    const bool bPressed = FGUI::INPUT.IsKeyPressed(MOUSE_1);
    const bool bReleased = FGUI::INPUT.IsKeyReleased(MOUSE_1);

    const auto fnSwatchIndex = [&]() -> int
    {
      if (!FGUI::INPUT.IsCursorInArea(popup.m_arSwatches))
      {
        return -1;
      }

      const int iIndex = (ptCursor.m_iX - popup.m_arSwatches.m_iLeft) / (kSwatch + kSwatchGap);
      if (iIndex < 0 || iIndex >= static_cast<int>(m_vHistory.size()))
      {
        return -1;
      }

      const int iSlot = popup.m_arSwatches.m_iLeft + iIndex * (kSwatch + kSwatchGap);
      if (ptCursor.m_iX < iSlot || ptCursor.m_iX >= iSlot + kSwatch || ptCursor.m_iY < popup.m_arSwatches.m_iTop || ptCursor.m_iY >= popup.m_arSwatches.m_iTop + kSwatch)
      {
        return -1;
      }

      return iIndex;
    };

    if (FGUI::INPUT.IsKeyPressed(MOUSE_2))
    {
      const int iIndex = fnSwatchIndex();
      if (iIndex >= 0)
      {
        m_vHistory.erase(m_vHistory.begin() + iIndex);
      }
    }

    if (bPressed)
    {
      m_bDragField = FGUI::INPUT.IsCursorInArea(popup.m_arField);
      m_bDragHue = FGUI::INPUT.IsCursorInArea(popup.m_arHue);

      if (FGUI::INPUT.IsCursorInArea(popup.m_arHex))
      {
        if (!m_pHex->IsEditing())
        {
          m_pHex->Input();
        }
      }
      else if (m_pHex->IsEditing())
      {
        m_pHex->Input();
        CommitHex();
      }

      const int iSwatchIndex = fnSwatchIndex();
      if (iSwatchIndex >= 0)
      {
        m_clrDefault.m_ucRed = m_vHistory[iSwatchIndex].m_ucRed;
        m_clrDefault.m_ucGreen = m_vHistory[iSwatchIndex].m_ucGreen;
        m_clrDefault.m_ucBlue = m_vHistory[iSwatchIndex].m_ucBlue;
        SyncFromColor();
        RememberColor(m_clrDefault);
        SyncHexField();
      }
      else if (!FGUI::INPUT.IsCursorInArea(popup.m_arPanel) && !FGUI::INPUT.IsCursorInArea(arSwatch) && !m_bDragField && !m_bDragHue)
      {
        m_bIsOpened = false;
      }
    }
    else if (bReleased)
    {
      if (m_bAdjusted)
      {
        RememberColor(m_clrDefault);
      }

      m_bDragField = false;
      m_bDragHue = false;
      m_bAdjusted = false;
    }

    if (m_bDragField && popup.m_arField.m_iRight > 0 && popup.m_arField.m_iBottom > 0)
    {
      m_flSaturation = std::clamp((ptCursor.m_iX - popup.m_arField.m_iLeft) / static_cast<float>(popup.m_arField.m_iRight), 0.f, 1.f);
      m_flValue = std::clamp(1.f - ((ptCursor.m_iY - popup.m_arField.m_iTop) / static_cast<float>(popup.m_arField.m_iBottom)), 0.f, 1.f);
      ApplyHSB();
      SyncHexField();
      m_bAdjusted = true;
    }
    else if (m_bDragHue && popup.m_arHue.m_iBottom > 0)
    {
      m_flHue = std::clamp((ptCursor.m_iY - popup.m_arHue.m_iTop) / static_cast<float>(popup.m_arHue.m_iBottom), 0.f, 0.999f);
      ApplyHSB();
      SyncHexField();
      m_bAdjusted = true;
    }

    if (!m_bIsOpened)
    {
      if (pContainer && pContainer->GetFocusedWidget() == shared_from_this())
      {
        pContainer->SetFocusedWidget(nullptr);
      }
      return;
    }

    if (pContainer)
    {
      pContainer->SetFocusedWidget(shared_from_this());

      if (FGUI::INPUT.IsCursorInArea(popup.m_arHex))
      {
        pContainer->SetCursor(CURSOR_STYLE::IBEAM);
      }
    }

    const bool bWasEditing = m_pHex->IsEditing();
    m_pHex->Update();
    if (bWasEditing && !m_pHex->IsEditing())
    {
      CommitHex();
    }
  }

  void CColorPicker::Input()
  {
    m_bIsOpened = !m_bIsOpened;
  }

  void CColorPicker::Save(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName]["red"] = m_clrDefault.m_ucRed;
    module[strFormatedWidgetName]["green"] = m_clrDefault.m_ucGreen;
    module[strFormatedWidgetName]["blue"] = m_clrDefault.m_ucBlue;
    module[strFormatedWidgetName]["alpha"] = m_clrDefault.m_ucAlpha;
  }

  void CColorPicker::Load(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    // change widget color to the one stored on file
    if (module.contains(strFormatedWidgetName))
    {
      m_clrDefault.m_ucRed = module[strFormatedWidgetName]["red"];
      m_clrDefault.m_ucGreen = module[strFormatedWidgetName]["green"];
      m_clrDefault.m_ucBlue = module[strFormatedWidgetName]["blue"];
      m_clrDefault.m_ucAlpha = module[strFormatedWidgetName]["alpha"];
    }
  }

  void CColorPicker::Tooltip()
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