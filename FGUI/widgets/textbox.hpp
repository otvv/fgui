//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_TEXTBOX_HH
#define FGUI_TEXTBOX_HH

// includes
#include <string>
#include <ctype.h>
#include <algorithm>
#include <cstdint>

// library includes
#include "widgets.hpp"

namespace FGUI
{
  using TEXTBOX_STYLE = enum struct ESTextBox_Style : int {
    NORMAL = 1,
    UPPERCASE,
    PASSWORD
  };

  class CTextBox : public FGUI::CWidgets
  {
  public:
    CTextBox();

    // @brief: set a custom text for the textbox
    // @args: std::string text = custom default text
    void SetText(std::string text);

    // @brief: get the current text of the textbox
    std::string GetText();

    // @brief: true while the caret is active
    bool IsEditing() const;

    bool RetainsFocus() const override;

    void OnFocusLost() override;

    // @brief: set custom text length
    // @args: unsigned int length = text length (characters allowed)
    void SetLength(unsigned int length);

    // @brief: set the textbox style (NORMAL = normal text; UPPERCASE = all text will be on uppercase; PASSWORD = all typed text will be replaced by a '*')
    // @args: FGUI::TEXTBOX_STYLE style = textbox style (flag)
    void SetStyle(FGUI::TEXTBOX_STYLE style);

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

  private:
    std::string KeyText(unsigned int key) const;
    int Repeat(unsigned int key, bool accelerate);
    void Remember();
    void InsertText(const std::string &text);
    void DeleteBackward(bool record);
    void DeleteForward(bool record);
    void MoveCaret(int direction);
    void MoveWord(int direction);
    void Copy() const;
    void Paste();
    void Cut();
    void Undo();

    int m_nStyle;
    std::vector<std::string> m_prgstrBackupText;
    std::string m_strCustomText;
    unsigned int m_uiInputPos;
    unsigned int m_uiLength;
    bool m_bIsGettingKey;
    bool m_bIsTextSelected;
    unsigned int m_uiHeldKey;
    unsigned int m_uiRepeatDelay;
    std::uint64_t m_ullNextRepeat;
  };

} // namespace FGUI

#endif // FGUI_TEXTBOX_HH