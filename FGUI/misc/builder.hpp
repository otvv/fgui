//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_BUILDER_HH
#define FGUI_BUILDER_HH

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../widgets/button.hpp"
#include "../widgets/checkbox.hpp"
#include "../widgets/colorpicker.hpp"
#include "../widgets/combobox.hpp"
#include "../widgets/container.hpp"
#include "../widgets/itemselector.hpp"
#include "../widgets/keybinder.hpp"
#include "../widgets/label.hpp"
#include "../widgets/listbox.hpp"
#include "../widgets/multibox.hpp"
#include "../widgets/slider.hpp"
#include "../widgets/tabpanel.hpp"
#include "../widgets/textbox.hpp"
#include "../widgets/widgets.hpp"

namespace FGUI
{
  class CBuilder
  {
  public:
    CBuilder &Animation(FGUI::ANIMATION type)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetAnimationType(type);
      }

      return *this;
    }

    CBuilder &AnimationSpeed(int milliseconds, bool enabled = true)
    {
      FGUI::CWidgets::SetAnimationSpeed(milliseconds);
      FGUI::CWidgets::SetAnimationEase(enabled);
      return *this;
    }

    CBuilder &Widget(std::shared_ptr<FGUI::CWidgets> widget)
    {
      m_pTemporaryWidget = std::move(widget);
      return *this;
    }

    CBuilder &Title(std::string title)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetTitle(std::move(title));
      }
      return *this;
    }

    CBuilder &Flow(FGUI::LAYOUT_FLOW flow)
    {
      if (auto container = As<CContainer>())
      {
        container->SetChildFlow(flow);
      }
      else if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetFlow(flow);
      }
      return *this;
    }

    CBuilder &Position(unsigned int x, unsigned int y)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetPosition(x, y);
      }
      return *this;
    }

    CBuilder &Tooltip(std::string tooltip)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetTooltip(std::move(tooltip));
      }
      return *this;
    }

    CBuilder &Size(unsigned int width, unsigned int height)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetSize(width, height);
      }
      return *this;
    }

    CBuilder &Font(std::string family, int size, bool bold)
    {
      return Font(std::move(family), size, static_cast<int>(FGUI::FONT_FLAG::NONE), bold);
    }

    CBuilder &Font(std::string family, int size, int flags = static_cast<int>(FGUI::FONT_FLAG::NONE), bool bold = false)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetFont(std::move(family), static_cast<unsigned int>(size), flags, bold);
      }
      return *this;
    }

    CBuilder &Font(FGUI::WIDGET_FONT font)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetFont(std::move(font));
      }
      return *this;
    }

    CBuilder &Flag(FGUI::WIDGET_FLAG flags)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetFlags(m_pTemporaryWidget->GetFlagMask() | static_cast<int>(flags));
      }
      return *this;
    }

    CBuilder &ScrollBar(bool onoff)
    {
      if (auto container = As<CContainer>())
      {
        container->SetScrollBarState(onoff);
      }
      return *this;
    }

    CBuilder &Medium(std::shared_ptr<FGUI::CWidgets> medium, int page)
    {
      if (m_pTemporaryWidget)
      {
        m_pTemporaryWidget->SetMedium(std::move(medium), page);
      }
      return *this;
    }

    CBuilder &Color(FGUI::COLOR color)
    {
      if (auto label = As<CLabel>())
      {
        label->SetColor(color);
      }
      else if (auto picker = As<CColorPicker>())
      {
        picker->SetColor(color);
      }
      return *this;
    }

    CBuilder &Color(std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha = 255)
    {
      return Color({red, green, blue, alpha});
    }

    CBuilder &Pixelation(unsigned int pixelation)
    {
      if (auto picker = As<CColorPicker>())
      {
        picker->SetPixelation(pixelation);
      }
      return *this;
    }

    CBuilder &Key(unsigned int key)
    {
      if (auto binder = As<CKeyBinder>())
      {
        binder->SetKey(key);
      }
      else if (auto container = AsRootContainer())
      {
        container->SetKey(key);
      }
      return *this;
    }

    CBuilder &Text(std::string text)
    {
      if (auto box = As<CTextBox>())
      {
        box->SetText(std::move(text));
      }
      else if (auto label = As<CLabel>())
      {
        label->SetTitle(std::move(text));
      }
      return *this;
    }

    CBuilder &Index(std::size_t index)
    {
      if (auto list = As<CListBox>())
      {
        list->SetIndex(index);
      }
      else if (auto combo = As<CComboBox>())
      {
        combo->SetIndex(index);
      }
      else if (auto tabs = As<CTabPanel>())
      {
        tabs->SetIndex(index);
      }
      return *this;
    }

    CBuilder &Value(float value)
    {
      if (auto slider = As<CSlider>())
      {
        slider->SetValue(value);
      }
      return *this;
    }

    CBuilder &Prefix(std::string prefix)
    {
      if (auto slider = As<CSlider>())
      {
        slider->SetPrefix(std::move(prefix));
      }
      return *this;
    }

    CBuilder &State(bool state)
    {
      if (auto checkbox = As<CCheckBox>())
      {
        checkbox->SetState(state);
      }
      else if (auto combo = As<CComboBox>())
      {
        combo->SetState(state);
      }
      else if (auto multi = As<CMultiBox>())
      {
        multi->SetState(state);
      }
      else if (auto container = AsRootContainer())
      {
        container->SetState(state);
      }
      return *this;
    }

    CBuilder &Entry(std::string title, unsigned int value = 0)
    {
      if (auto combo = As<CComboBox>())
      {
        combo->AddEntry(std::move(title), value);
      }
      else if (auto multi = As<CMultiBox>())
      {
        multi->AddEntry(std::move(title), static_cast<bool>(value));
      }
      else if (auto list = As<CListBox>())
      {
        list->AddEntry(std::move(title), value);
      }
      else if (auto tabs = As<CTabPanel>())
      {
        tabs->AddTab(std::move(title));
        tabs->SetIndex(value);
      }
      else if (auto selector = As<CItemSelector>())
      {
        selector->AddEntry(std::move(title), value);
      }
      return *this;
    }

    CBuilder &Entries(std::vector<std::string> entries)
    {
      if (auto panel = As<CTabPanel>())
      {
        for (std::string &tab : entries)
        {
          panel->AddTab(std::move(tab));
        }
        return *this;
      }

      for (std::string &entry : entries)
      {
        Entry(std::move(entry));
      }
      return *this;
    }

    CBuilder &Style(FGUI::LABEL_STYLE style)
    {
      if (auto label = As<CLabel>())
      {
        label->SetStyle(style);
      }
      return *this;
    }

    CBuilder &Style(FGUI::TEXTBOX_STYLE style)
    {
      if (auto box = As<CTextBox>())
      {
        box->SetStyle(style);
      }
      return *this;
    }

    CBuilder &Style(FGUI::TAB_STYLE style)
    {
      if (auto tabs = As<CTabPanel>())
      {
        tabs->SetStyle(style);
      }
      return *this;
    }

    CBuilder &Style(FGUI::KEY_BINDER_STYLE style)
    {
      if (auto binder = As<CKeyBinder>())
      {
        binder->SetStyle(style);
      }
      return *this;
    }

    CBuilder &Callback(std::function<void()> callback)
    {
      if (auto combo = As<CComboBox>())
      {
        combo->AddCallback(callback);
      }
      else if (auto label = As<CLabel>())
      {
        label->AddCallback(callback);
      }
      else if (auto checkbox = As<CCheckBox>())
      {
        checkbox->AddCallback(callback);
      }
      else if (auto button = As<CButton>())
      {
        button->AddCallback(callback);
      }
      else if (auto list = As<CListBox>())
      {
        list->AddCallback(callback);
      }
      else if (auto container = AsRootContainer())
      {
        container->AddCallback(std::move(callback));
      }
      return *this;
    }

    CBuilder &HREF(std::string href)
    {
      if (auto label = As<CLabel>())
      {
        label->AddLinkCallback(std::move(href));
      }
      return *this;
    }

    CBuilder &Range(float min, float max)
    {
      if (auto slider = As<CSlider>())
      {
        slider->SetRange(min, max);
      }
      return *this;
    }

    CBuilder &Length(unsigned int length)
    {
      if (auto box = As<CTextBox>())
      {
        box->SetLength(length);
      }
      return *this;
    }

    CBuilder &Tab(std::string tab)
    {
      if (auto tabs = As<CTabPanel>())
      {
        tabs->AddTab(std::move(tab));
      }
      return *this;
    }

    CBuilder &Tabs(std::vector<std::string> tabs)
    {
      if (auto panel = As<CTabPanel>())
      {
        for (std::string &tab : tabs)
        {
          panel->AddTab(std::move(tab));
        }
      }
      return *this;
    }

    CBuilder &SpawnIn(std::shared_ptr<FGUI::CContainer> container, bool padding = true)
    {
      if (m_pTemporaryWidget && container)
      {
        container->AddWidget(m_pTemporaryWidget, padding);
      }
      return *this;
    }

  private:
    template <typename T>
    std::shared_ptr<T> As() const
    {
      if (!m_pTemporaryWidget)
      {
        return nullptr;
      }
      return std::dynamic_pointer_cast<T>(m_pTemporaryWidget);
    }

    std::shared_ptr<CContainer> AsRootContainer() const
    {
      auto container = As<CContainer>();
      if (container && !container->GetParentWidget())
      {
        return container;
      }
      return nullptr;
    }

    std::shared_ptr<FGUI::CWidgets> m_pTemporaryWidget = nullptr;
  };

} // namespace FGUI

#endif // FGUI_BUILDER_HH
