//
// FGUI - canonical key identifiers (indexed into CInput state)
//

#ifndef FGUI_KEYS_HH
#define FGUI_KEYS_HH

#include <cstdint>

namespace FGUI
{
  // Stable logical keys. Values match the indices used by saved configs.
  // The current poller fills these slots from the host OS.
  enum class KEY : std::uint32_t
  {
    Invalid = 0,
    Mouse1 = 1,
    Mouse2 = 2,
    Mouse3 = 4,
    Mouse4 = 5,
    Mouse5 = 6,

    Backspace = 8,
    Tab = 9,
    Enter = 13,
    Shift = 16,
    Control = 17,
    Alt = 18,
    Pause = 19,
    CapsLock = 20,
    Escape = 27,
    Space = 32,
    PageUp = 33,
    PageDown = 34,
    End = 35,
    Home = 36,
    Left = 37,
    Up = 38,
    Right = 39,
    Down = 40,
    Insert = 45,
    Delete = 46,

    Digit0 = 48,
    Digit1 = 49,
    Digit2 = 50,
    Digit3 = 51,
    Digit4 = 52,
    Digit5 = 53,
    Digit6 = 54,
    Digit7 = 55,
    Digit8 = 56,
    Digit9 = 57,

    A = 65,
    B = 66,
    C = 67,
    D = 68,
    E = 69,
    F = 70,
    G = 71,
    H = 72,
    I = 73,
    J = 74,
    K = 75,
    L = 76,
    M = 77,
    N = 78,
    O = 79,
    P = 80,
    Q = 81,
    R = 82,
    S = 83,
    T = 84,
    U = 85,
    V = 86,
    W = 87,
    X = 88,
    Y = 89,
    Z = 90,

    LeftWindows = 91,
    RightWindows = 92,

    Numpad0 = 96,
    Numpad1 = 97,
    Numpad2 = 98,
    Numpad3 = 99,
    Numpad4 = 100,
    Numpad5 = 101,
    Numpad6 = 102,
    Numpad7 = 103,
    Numpad8 = 104,
    Numpad9 = 105,
    NumpadMultiply = 106,
    NumpadAdd = 107,
    NumpadSubtract = 109,
    NumpadDecimal = 110,
    NumpadDivide = 111,

    F1 = 112,
    F2 = 113,
    F3 = 114,
    F4 = 115,
    F5 = 116,
    F6 = 117,
    F7 = 118,
    F8 = 119,
    F9 = 120,
    F10 = 121,
    F11 = 122,
    F12 = 123,

    ScrollLock = 145,

    LeftShift = 160,
    RightShift = 161,
    LeftControl = 162,
    RightControl = 163,
    LeftMenu = 164,
    RightMenu = 165,

    Semicolon = 186,
    Equal = 187,
    Comma = 188,
    Minus = 189,
    Period = 190,
    Slash = 191,
    Tilde = 192,
    LeftBracket = 219,
    Backslash = 220,
    RightBracket = 221,
    Quote = 222,
  };

  constexpr unsigned int KeyIndex(KEY key)
  {
    return static_cast<unsigned int>(key);
  }

  inline const char *KeyLabel(unsigned int key)
  {
    switch (static_cast<KEY>(key))
    {
    case KEY::Invalid: return "INVALID";
    case KEY::Mouse1: return "MOUSE1";
    case KEY::Mouse2: return "MOUSE2";
    case KEY::Mouse3: return "MOUSE3";
    case KEY::Mouse4: return "MOUSE4";
    case KEY::Mouse5: return "MOUSE5";
    case KEY::Backspace: return "BACKSPACE";
    case KEY::Tab: return "TAB";
    case KEY::Enter: return "ENTER";
    case KEY::Shift: return "SHIFT";
    case KEY::Control: return "CONTROL";
    case KEY::Alt: return "ALT";
    case KEY::Pause: return "PAUSE";
    case KEY::CapsLock: return "CAPSLOCK";
    case KEY::Escape: return "ESC";
    case KEY::Space: return "SPACE";
    case KEY::PageUp: return "PAGEUP";
    case KEY::PageDown: return "PAGEDOWN";
    case KEY::End: return "END";
    case KEY::Home: return "HOME";
    case KEY::Left: return "LEFT";
    case KEY::Up: return "UP";
    case KEY::Right: return "RIGHT";
    case KEY::Down: return "DOWN";
    case KEY::Insert: return "INS";
    case KEY::Delete: return "DEL";
    case KEY::Digit0: return "0";
    case KEY::Digit1: return "1";
    case KEY::Digit2: return "2";
    case KEY::Digit3: return "3";
    case KEY::Digit4: return "4";
    case KEY::Digit5: return "5";
    case KEY::Digit6: return "6";
    case KEY::Digit7: return "7";
    case KEY::Digit8: return "8";
    case KEY::Digit9: return "9";
    case KEY::A: return "A";
    case KEY::B: return "B";
    case KEY::C: return "C";
    case KEY::D: return "D";
    case KEY::E: return "E";
    case KEY::F: return "F";
    case KEY::G: return "G";
    case KEY::H: return "H";
    case KEY::I: return "I";
    case KEY::J: return "J";
    case KEY::K: return "K";
    case KEY::L: return "L";
    case KEY::M: return "M";
    case KEY::N: return "N";
    case KEY::O: return "O";
    case KEY::P: return "P";
    case KEY::Q: return "Q";
    case KEY::R: return "R";
    case KEY::S: return "S";
    case KEY::T: return "T";
    case KEY::U: return "U";
    case KEY::V: return "V";
    case KEY::W: return "W";
    case KEY::X: return "X";
    case KEY::Y: return "Y";
    case KEY::Z: return "Z";
    case KEY::LeftWindows: return "LWIN";
    case KEY::RightWindows: return "RWIN";
    case KEY::Numpad0: return "NUM0";
    case KEY::Numpad1: return "NUM1";
    case KEY::Numpad2: return "NUM2";
    case KEY::Numpad3: return "NUM3";
    case KEY::Numpad4: return "NUM4";
    case KEY::Numpad5: return "NUM5";
    case KEY::Numpad6: return "NUM6";
    case KEY::Numpad7: return "NUM7";
    case KEY::Numpad8: return "NUM8";
    case KEY::Numpad9: return "NUM9";
    case KEY::NumpadMultiply: return "*";
    case KEY::NumpadAdd: return "+";
    case KEY::NumpadSubtract: return "-";
    case KEY::NumpadDecimal: return ".";
    case KEY::NumpadDivide: return "/";
    case KEY::F1: return "F1";
    case KEY::F2: return "F2";
    case KEY::F3: return "F3";
    case KEY::F4: return "F4";
    case KEY::F5: return "F5";
    case KEY::F6: return "F6";
    case KEY::F7: return "F7";
    case KEY::F8: return "F8";
    case KEY::F9: return "F9";
    case KEY::F10: return "F10";
    case KEY::F11: return "F11";
    case KEY::F12: return "F12";
    case KEY::ScrollLock: return "SCROLL";
    case KEY::LeftShift: return "LSHIFT";
    case KEY::RightShift: return "RSHIFT";
    case KEY::LeftControl: return "LCONTROL";
    case KEY::RightControl: return "RCONTROL";
    case KEY::Semicolon: return ";";
    case KEY::Equal: return "+";
    case KEY::Comma: return ",";
    case KEY::Minus: return "-";
    case KEY::Period: return ".";
    case KEY::Slash: return "/?";
    case KEY::Tilde: return "~";
    case KEY::LeftBracket: return "{";
    case KEY::Backslash: return "\\";
    case KEY::RightBracket: return "}";
    case KEY::Quote: return "/";
    default: return "";
    }
  }

  inline const char *KeyChar(unsigned int key)
  {
    switch (static_cast<KEY>(key))
    {
    case KEY::Digit0: return "0";
    case KEY::Digit1: return "1";
    case KEY::Digit2: return "2";
    case KEY::Digit3: return "3";
    case KEY::Digit4: return "4";
    case KEY::Digit5: return "5";
    case KEY::Digit6: return "6";
    case KEY::Digit7: return "7";
    case KEY::Digit8: return "8";
    case KEY::Digit9: return "9";
    case KEY::A: return "a";
    case KEY::B: return "b";
    case KEY::C: return "c";
    case KEY::D: return "d";
    case KEY::E: return "e";
    case KEY::F: return "f";
    case KEY::G: return "g";
    case KEY::H: return "h";
    case KEY::I: return "i";
    case KEY::J: return "j";
    case KEY::K: return "k";
    case KEY::L: return "l";
    case KEY::M: return "m";
    case KEY::N: return "n";
    case KEY::O: return "o";
    case KEY::P: return "p";
    case KEY::Q: return "q";
    case KEY::R: return "r";
    case KEY::S: return "s";
    case KEY::T: return "t";
    case KEY::U: return "u";
    case KEY::V: return "v";
    case KEY::W: return "w";
    case KEY::X: return "x";
    case KEY::Y: return "y";
    case KEY::Z: return "z";
    case KEY::Numpad0: return "0";
    case KEY::Numpad1: return "1";
    case KEY::Numpad2: return "2";
    case KEY::Numpad3: return "3";
    case KEY::Numpad4: return "4";
    case KEY::Numpad5: return "5";
    case KEY::Numpad6: return "6";
    case KEY::Numpad7: return "7";
    case KEY::Numpad8: return "8";
    case KEY::Numpad9: return "9";
    case KEY::NumpadMultiply: return "*";
    case KEY::NumpadAdd: return "+";
    case KEY::NumpadSubtract: return "-";
    case KEY::NumpadDecimal: return ".";
    case KEY::NumpadDivide: return "/";
    case KEY::Semicolon: return ";";
    case KEY::Equal: return "+";
    case KEY::Comma: return ",";
    case KEY::Minus: return "-";
    case KEY::Period: return ".";
    case KEY::Slash: return "/?";
    case KEY::Tilde: return "~";
    case KEY::LeftBracket: return "{";
    case KEY::Backslash: return "\\";
    case KEY::RightBracket: return "}";
    case KEY::Quote: return "/";
    default: return "";
    }
  }

} // namespace FGUI

#endif // FGUI_KEYS_HH