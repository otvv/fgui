//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_HELPERS_HH
#define FGUI_HELPERS_HH

#include "../input/keys.hpp"

// This is used to supress unused variable warnings
template <typename... T>
inline void IGNORE_ARGS(T &&...) {}

// Canonical keys. Values match the Win32 virtual-key indices used by saved configs.
#define MOUSE_1 FGUI::KeyIndex(FGUI::KEY::Mouse1)
#define MOUSE_2 FGUI::KeyIndex(FGUI::KEY::Mouse2)
#define KEY_ESCAPE FGUI::KeyIndex(FGUI::KEY::Escape)
#define KEY_ENTER FGUI::KeyIndex(FGUI::KEY::Enter)
#define KEY_BACKSPACE FGUI::KeyIndex(FGUI::KEY::Backspace)
#define KEY_LSHIFT FGUI::KeyIndex(FGUI::KEY::LeftShift)
#define KEY_RSHIFT FGUI::KeyIndex(FGUI::KEY::RightShift)
#define KEY_DELETE FGUI::KeyIndex(FGUI::KEY::Delete)
#define KEY_LEFT FGUI::KeyIndex(FGUI::KEY::Left)
#define KEY_RIGHT FGUI::KeyIndex(FGUI::KEY::Right)
#define KEY_LCONTROL FGUI::KeyIndex(FGUI::KEY::LeftControl)
#define KEY_RCONTROL FGUI::KeyIndex(FGUI::KEY::RightControl)
#define KEY_A FGUI::KeyIndex(FGUI::KEY::A)
#define KEY_C FGUI::KeyIndex(FGUI::KEY::C)
#define KEY_V FGUI::KeyIndex(FGUI::KEY::V)
#define KEY_X FGUI::KeyIndex(FGUI::KEY::X)
#define KEY_Z FGUI::KeyIndex(FGUI::KEY::Z)
#define KEY_HOME FGUI::KeyIndex(FGUI::KEY::Home)
#define KEY_END FGUI::KeyIndex(FGUI::KEY::End)
#define KEY_SPACE FGUI::KeyIndex(FGUI::KEY::Space)

#endif // FGUI_HELPERS_HH