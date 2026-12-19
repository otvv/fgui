//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_COLORPICKER_HH
#define FGUI_COLORPICKER_HH

#include <memory>
#include <vector>

// library includes
#include "widgets.hpp"
#include "textbox.hpp"

namespace FGUI
{
  class CColorPicker : public FGUI::CWidgets
  {
  public:
    CColorPicker();

    // @brief: sets the default color
    // @args: FGUI::COLOR color = default color
    void SetColor(FGUI::COLOR color);

    // @brief: returns the current color
    FGUI::COLOR GetColor();

    // @brief: set the pixelation of the color picker
    // @args: unsigned int pixelation = pixelation amount
    void SetPixelation(unsigned int pixelation);

    // @brief: returns the current pixelation of the color picker
    unsigned int GetPixelation();

    // @brief: populate widget geometry (draw widget)
    // @args: FGUI::WIDGET_STATUS status = widget status (HOVERED, etc)
    void Geometry(FGUI::WIDGET_STATUS status) override;

    // @brief: handle update operations on the widget
    void Update() override;

    // @brief: handle input inside the widget
    void Input() override;

    // @brief: save the widget state
    // @args: nlohmann::json module = json module
    void Save(nlohmann::json& module) override;

    // @brief: load the widget state
    // @args: nlohmann::json module = json module
    void Load(nlohmann::json& module) override;

    // @brief: handle widget tooltips
    void Tooltip() override;

    FGUI::AREA InteractiveArea() override;

    bool RetainsFocus() const override;

    bool HasOpenDropdown() const override;

    void OnFocusLost() override;

  private:
    struct SPopup_t
    {
      FGUI::AREA m_arPanel;
      FGUI::AREA m_arField;
      FGUI::AREA m_arHue;
      FGUI::AREA m_arHex;
      FGUI::AREA m_arSwatches;
    };

    SPopup_t Popup() const;
    void EnsureHex();
    void SyncFromColor();
    void ApplyHSB();
    void SyncHexField();
    void CommitHex();
    void RememberColor(FGUI::COLOR color);
    std::string HexString() const;
    bool ParseHex(const std::string &text, FGUI::COLOR &color) const;

    FGUI::COLOR m_clrDefault;
    unsigned int m_uiPixelation;
    bool m_bIsOpened;
    bool m_bDragField;
    bool m_bDragHue;
    bool m_bAdjusted;
    float m_flHue;
    float m_flSaturation;
    float m_flValue;
    std::vector<FGUI::COLOR> m_vHistory;
    std::shared_ptr<FGUI::CTextBox> m_pHex;
  };

} // namespace FGUI

#endif // FGUI_COLORPICKER_HH