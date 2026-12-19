//
// FGUI - shared combo/multibox dropdown list
//

#ifndef FGUI_DROPDOWN_HH
#define FGUI_DROPDOWN_HH

#include "../widgets/widgets.hpp"
#include "../widgets/container.hpp"
#include "scroll.hpp"

#include <algorithm>

namespace FGUI
{
  namespace Dropdown
  {
    constexpr int kMaxRows = 10;
    constexpr int kCue = 26;
    constexpr int kPanelOffset = 21;

    struct Metrics
    {
      int count = 0;
      int visible = 0;
      float maxScroll = 0.f;
      int panelTop = 0;
      int panelHeight = 0;
    };

    inline Metrics Measure(int count, int entrySpacing, int widgetTop)
    {
      Metrics metrics;
      metrics.count = count;
      metrics.visible = count > kMaxRows ? kMaxRows : count;
      metrics.maxScroll = static_cast<float>(std::max(0, count - metrics.visible) * entrySpacing);
      metrics.panelTop = widgetTop + kPanelOffset;
      metrics.panelHeight = metrics.visible * entrySpacing;
      return metrics;
    }

    inline AREA PanelArea(int left, int width, const Metrics &metrics)
    {
      return {left, metrics.panelTop, width, metrics.panelHeight};
    }

    inline bool RowVisible(int rowY, int entrySpacing, const Metrics &metrics)
    {
      return rowY + entrySpacing > metrics.panelTop && rowY < metrics.panelTop + metrics.panelHeight;
    }

    inline int RowY(int index, int entrySpacing, float offset, const Metrics &metrics)
    {
      return metrics.panelTop + static_cast<int>(static_cast<float>(index * entrySpacing) - offset);
    }

    inline void Update(bool opened, DIMENSION &size, int customHeight, int extraHeight, int entrySpacing, int count, CEaseScroll &scroll, CHoldRepeat &hold, CFade &fadeTop, CFade &fadeBottom, bool fadeAnim, bool scrollAnim, const std::shared_ptr<CWidgets> &self)
    {
      const Metrics metrics = Measure(count, entrySpacing, 0);

      if (opened)
      {
        const int nextHeight = entrySpacing + (metrics.visible * entrySpacing) + extraHeight;
        if (size.m_iHeight != nextHeight)
        {
          size.m_iHeight = nextHeight;
          self->InvalidateLayout();
        }

        const FGUI::POINT origin = self->GetAbsolutePosition();
        const AREA panel = PanelArea(origin.m_iX, size.m_iWidth, Measure(count, entrySpacing, origin.m_iY));

        if (INPUT.IsCursorInArea(panel) && metrics.maxScroll > 0.f)
        {
          const int wheel = INPUT.ConsumeWheel();
          if (wheel != 0)
          {
            scroll.Nudge(static_cast<float>(-wheel * entrySpacing), metrics.maxScroll);
          }

          const bool showTop = scroll.Target() > 1.f;
          const bool showBottom = scroll.Target() < metrics.maxScroll - 1.f;
          const AREA top = {panel.m_iLeft, panel.m_iTop, panel.m_iRight, kCue};
          const AREA bottom = {panel.m_iLeft, panel.m_iTop + panel.m_iBottom - kCue, panel.m_iRight, kCue};
          const bool onTop = showTop && INPUT.IsCursorInArea(top);
          const bool onBottom = showBottom && INPUT.IsCursorInArea(bottom);

          if (onTop || onBottom)
          {
            if (const auto container = self->GetParentContainer())
            {
              container->SetCursor(CURSOR_STYLE::HAND);
            }

            const int steps = hold.Steps(INPUT.IsKeyPressed(MOUSE_1), INPUT.IsKeyHeld(MOUSE_1));
            if (steps != 0)
            {
              scroll.Nudge(static_cast<float>((onBottom ? steps : -steps) * entrySpacing), metrics.maxScroll);
            }
          }
        }
      }
      else
      {
        if (size.m_iHeight != customHeight)
        {
          size.m_iHeight = customHeight;
          self->InvalidateLayout();
        }
        scroll.Snap(0.f, 0.f);
      }

      scroll.Update(scrollAnim);

      const float top = opened && metrics.maxScroll > 0.f ? std::min(scroll.Offset() / static_cast<float>(entrySpacing), 1.f) : 0.f;
      const float bottom = opened && metrics.maxScroll > 0.f ? std::min((metrics.maxScroll - scroll.Offset()) / static_cast<float>(entrySpacing), 1.f) : 0.f;
      fadeTop.Toward(top, fadeAnim);
      fadeBottom.Toward(bottom, fadeAnim);
    }

    inline int HitRow(int left, int width, int entrySpacing, float offset, const Metrics &metrics)
    {
      for (int index = 0; index < metrics.count; ++index)
      {
        const int rowY = RowY(index, entrySpacing, offset, metrics);
        if (!RowVisible(rowY, entrySpacing, metrics))
        {
          continue;
        }

        const AREA row = {left, rowY, width, entrySpacing};
        if (INPUT.IsCursorInArea(row))
        {
          return index;
        }
      }

      return -1;
    }

    inline bool OnScrollCue(int left, int width, const Metrics &metrics, float scrollTarget)
    {
      const AREA top = {left, metrics.panelTop, width, kCue};
      const AREA bottom = {left, metrics.panelTop + metrics.panelHeight - kCue, width, kCue};
      return (scrollTarget > 1.f && INPUT.IsCursorInArea(top)) || (scrollTarget < metrics.maxScroll - 1.f && INPUT.IsCursorInArea(bottom));
    }

    template <typename IsHot>
    inline void DrawRows(int left, int width, int entrySpacing, float offset, FONT font, const std::vector<std::string> &names, const Metrics &metrics, IsHot isHot)
    {
      STYLE.Panel(left, metrics.panelTop, width, metrics.panelHeight);
      RENDER.PushClip(left + 1, metrics.panelTop + 1, width - 2, metrics.panelHeight - 2);

      for (int index = 0; index < metrics.count; ++index)
      {
        const int rowY = RowY(index, entrySpacing, offset, metrics);
        if (!RowVisible(rowY, entrySpacing, metrics))
        {
          continue;
        }

        const AREA row = {left, rowY, width, entrySpacing};
        const bool atBottom = std::abs((rowY + entrySpacing) - (metrics.panelTop + metrics.panelHeight)) <= 2;

        if (isHot(index, row))
        {
          STYLE.Selection(row.m_iLeft + 1, row.m_iTop, row.m_iRight - 2, row.m_iBottom);
          RENDER.Text(row.m_iLeft + 8, row.m_iTop + 2, font, {255, 255, 255}, names[static_cast<std::size_t>(index)]);
        }
        else
        {
          if (!atBottom)
          {
            RENDER.Rectangle(row.m_iLeft + 1, (row.m_iTop + row.m_iBottom) - 1, row.m_iRight - 2, 1, STYLE.Hairline());
          }
          RENDER.Text(row.m_iLeft + 8, row.m_iTop + 2, font, STYLE.Text(), names[static_cast<std::size_t>(index)]);
        }
      }

      RENDER.PopClip();
    }

    inline void DrawCues(int left, int width, const Metrics &metrics, float topFade, float bottomFade)
    {
      STYLE.ScrollCue(left, metrics.panelTop, width, kCue, false, false, topFade);
      STYLE.ScrollCue(left, metrics.panelTop + metrics.panelHeight - kCue, width, kCue, true, false, bottomFade);
    }
  } // namespace Dropdown
} // namespace FGUI

#endif // FGUI_DROPDOWN_HH
