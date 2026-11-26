//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_HELPERS_HH
#define FGUI_HELPERS_HH

// This is used to supress unused variable warnings
template <typename... T>
inline void IGNORE_ARGS(T &&...) {}

// Win32 virtual-key codes. The input system samples these with GetAsyncKeyState.
#define MOUSE_1 1
#define MOUSE_2 2
#define KEY_ESCAPE 27
#define KEY_ENTER 13
#define KEY_BACKSPACE 8
#define KEY_LSHIFT 160
#define KEY_RSHIFT 161
#define KEY_DELETE 46
#define KEY_LEFT 37
#define KEY_RIGHT 39
#define KEY_LCONTROL 162
#define KEY_RCONTROL 163
#define KEY_A 65
#define KEY_C 67
#define KEY_V 86
#define KEY_X 88
#define KEY_Z 90
#define KEY_HOME 36
#define KEY_END 35
#define KEY_SPACE 32

#endif // FGUI_HELPERS_HH
