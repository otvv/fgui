//
// FGUI - feature rich graphical user interface
//

// library includes
#include "slider.hpp"
#include "container.hpp"

namespace FGUI
{

  CSlider::CSlider()
  {
    m_strTitle = "Slider";
    m_strPrefix = "";
    m_dmSize = {100, 2};
    m_dmSliderThumbSize = {8, 6};
    m_flValue = 0.f;
    m_bIsDragging = false;
    m_rngBoundaries = {0.f, 0.f};
    m_anyFont = 0;
    m_strTooltip = "";
    m_nType = static_cast<int>(WIDGET_TYPE::SLIDER);
    m_nFlags = static_cast<int>(WIDGET_FLAG::DRAWABLE) | static_cast<int>(WIDGET_FLAG::CLICKABLE) | static_cast<int>(WIDGET_FLAG::SAVABLE);
  }

  void CSlider::SetValue(float value)
  {
    m_flValue = value;
  }

  float CSlider::GetValue()
  {
    return m_flValue;
  }

  void CSlider::SetRange(float min, float max)
  {
    m_rngBoundaries.m_flMin = min;
    m_rngBoundaries.m_flMax = max;
  }

  void CSlider::SetPrefix(std::string prefix)
  {
    m_strPrefix = prefix;
  }

  void CSlider::Geometry(FGUI::WIDGET_STATUS status)
  {
    FGUI::AREA arWidgetRegion = {GetAbsolutePosition().m_iX, GetAbsolutePosition().m_iY, m_dmSize.m_iWidth, m_dmSize.m_iHeight};

    FGUI::DIMENSION dmTitleTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTitle);
    const std::string strValueMeasure = std::to_string(static_cast<int>(m_flValue)) + (m_strPrefix.length() > 0 ? " " + m_strPrefix : "");
    FGUI::DIMENSION dmValueTextSize = FGUI::RENDER.GetTextSize(m_anyFont, strValueMeasure);

    // slider position ratio
    const float flSpan = m_rngBoundaries.m_flMax - m_rngBoundaries.m_flMin;
    float flRatio = flSpan != 0.f ? (m_flValue - m_rngBoundaries.m_flMin) / flSpan : 0.f;
    float flLocation = (flRatio * m_dmSize.m_iWidth);

    // slider body, same field fill and outline as the other controls
    const int iTrackY = arWidgetRegion.m_iTop - 2;
    FGUI::STYLE.DropShadow(arWidgetRegion.m_iLeft, iTrackY, arWidgetRegion.m_iRight, 6, 3, 4);
    FGUI::RENDER.RoundedRectangle(arWidgetRegion.m_iLeft, iTrackY, arWidgetRegion.m_iRight, 6, 3, FGUI::STYLE.Border());
    FGUI::RENDER.RoundedRectangle(arWidgetRegion.m_iLeft + 1, iTrackY + 1, arWidgetRegion.m_iRight - 2, 4, 2, FGUI::STYLE.Field(), false, true);
    if (flLocation > 2.f)
    {
      FGUI::RENDER.RoundedRectangle(arWidgetRegion.m_iLeft + 1, iTrackY + 1, static_cast<int>(flLocation) - 2, 4, 2, FGUI::STYLE.Accent(), false, true);
    }

    // slider thumb
    FGUI::STYLE.DropShadow((arWidgetRegion.m_iLeft + static_cast<int>(flLocation)) - 2, arWidgetRegion.m_iTop - 3, 10, 10, 5, 4);
    FGUI::RENDER.RoundedRectangle((arWidgetRegion.m_iLeft + flLocation) - 2, (arWidgetRegion.m_iTop - 3), 10, 10, 5, FGUI::STYLE.Text(), false, true);

    // slider label & value
    const std::string strValue = std::to_string(static_cast<int>(m_flValue)) + (m_strPrefix.length() > 0 ? " " + m_strPrefix : "");
    const int iValueX = (arWidgetRegion.m_iLeft + arWidgetRegion.m_iRight) - dmValueTextSize.m_iWidth;
    const int iValueY = (arWidgetRegion.m_iTop - dmTitleTextSize.m_iHeight) - 7;
    FGUI::RENDER.Text(arWidgetRegion.m_iLeft, iValueY, m_anyFont, FGUI::STYLE.Text(), m_strTitle);
    FGUI::RENDER.RoundedRectangle(iValueX - 6, iValueY - 1, dmValueTextSize.m_iWidth + 12, dmValueTextSize.m_iHeight + 2, 4, FGUI::STYLE.Surface());
    FGUI::RENDER.Text(iValueX, iValueY, m_anyFont, FGUI::STYLE.SoftAccent(), strValue);

    IGNORE_ARGS(status);
  }

  void CSlider::Update()
  {
    // if the user is dragging the slider
    if (m_bIsDragging)
    {
      FGUI::POINT ptCursorPos = FGUI::INPUT.GetCursorPos();

      if (FGUI::INPUT.IsKeyHeld(MOUSE_1))
      {
        float flXPosDelta = 0.f;
        float flRatio = 0.f;

        // change slider value based on mouse movement
        flXPosDelta = (ptCursorPos.m_iX - GetAbsolutePosition().m_iX);

        // clamp thumb position
        if (flXPosDelta < 0.f)
        {
          flXPosDelta = 0.f;
        }
        else if (flXPosDelta >= m_dmSize.m_iWidth)
        {
          flXPosDelta = m_dmSize.m_iWidth;
        }

        // calculate slider ratio
        flRatio = m_dmSize.m_iWidth > 0 ? flXPosDelta / static_cast<float>(m_dmSize.m_iWidth) : 0.f;

        // change slider value
        m_flValue = m_rngBoundaries.m_flMin + (m_rngBoundaries.m_flMax - m_rngBoundaries.m_flMin) * flRatio;
      }
      else
      {
        m_bIsDragging = false;
      }
    }

    // stop slider if another widget is being focused
    if (const auto pContainer = GetParentContainer())
    {
      if (pContainer->GetFocusedWidget())
      {
        m_bIsDragging = false;
      }
    }
  }

  void CSlider::Input()
  {
    m_bIsDragging = true;
  }

  void CSlider::Save(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    module[strFormatedWidgetName] = m_flValue;
  }

  void CSlider::Load(nlohmann::json &module)
  {
    // remove spaces from widget name
    std::string strFormatedWidgetName = GetTitle();
    std::replace(strFormatedWidgetName.begin(), strFormatedWidgetName.end(), ' ', '_');

    // change widget value to the one stored on file
    if (module.contains(strFormatedWidgetName))
    {
      m_flValue = module[strFormatedWidgetName];
    }
  }

  void CSlider::Tooltip()
  {
    if (m_strTooltip.length() > 1 && !m_bIsDragging)
    {
      FGUI::DIMENSION dmTooltipTextSize = FGUI::RENDER.GetTextSize(m_anyFont, m_strTooltip);

      FGUI::AREA arTooltipRegion = {(FGUI::INPUT.GetCursorPos().m_iX + 10), (FGUI::INPUT.GetCursorPos().m_iY + 10), (dmTooltipTextSize.m_iWidth + 10), (dmTooltipTextSize.m_iHeight + 10)};

      FGUI::STYLE.Tooltip(arTooltipRegion.m_iLeft, arTooltipRegion.m_iTop, arTooltipRegion.m_iRight, arTooltipRegion.m_iBottom);
      FGUI::RENDER.Text(arTooltipRegion.m_iLeft + (arTooltipRegion.m_iRight / 2) - (dmTooltipTextSize.m_iWidth / 2),
                        arTooltipRegion.m_iTop + (arTooltipRegion.m_iBottom / 2) - (dmTooltipTextSize.m_iHeight / 2), m_anyFont, FGUI::STYLE.Text(), m_strTooltip);
    }
  }

} // namespace FGUI