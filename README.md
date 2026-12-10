<p align="center">
  <img width="185" src="resources/repo/fgui_logo.png" alt="logo">
</p>

<p align="center">
    <a href="https://en.wikipedia.org/wiki/C%2B%2B"><img width="120" height="30" src="resources/repo/language.svg" alt="c++"></a>
    <a href="https://github.com/otvv/fgui/blob/master/LICENSE"><img width="120" height="30" src="resources/repo/license.svg" alt="mit"></a>
</p>

***

A object-oriented gui framework written in **C++**. This framework is mainly aimed towards game hacking, but you can use it for anything you feel suited.

	* Built-in Direct3D 12 renderer and Win32 input.
	* Experimental backdrop blur support for both window Container and GroupBoxes. (BeginFrame screenshots the frame behind FGUI and uses that image.)
	* A public color scheme in FGUI/config.hpp. Change the m_clr* fields there, or assign FGUI::CONFIG at runtime.
	* Advanced scrolling support. (Containers, GroupBoxes, ComboBoxes, MultiBoxes, ListBoxes and TabPanels).
	* Auto placement. Widgets stack vertically. Position() keeps a manual spot. Group boxes tile across the window and resize, wrapping onto the next row, so four of them form a square. Flow(HORIZONTAL) uses that same wrap on any widget.
	* Added more functionality to labels and buttons such as the ability to navigate to parts of the menu with another widget. (See HREF.)
	(Search functionality will be added in the future.)
	* It comes with a built-in config system. (The library is using json (https://github.com/nlohmann/json) as a file parser.)
	* CMake support. (C++17. It builds the static library and the demo window.)

You can visit the [wiki (not ready yet)](https://github.com/otvv/fgui/wiki) page for widgets, function documentation and a how to setup guide.

![img1](resources/repo/fgui_default_layout.png)

To compile it, open a terminal in the repository folder and run: (the content bellow will be moved to the wiki at a later time)

	cmake -S . -B build
	cmake --build build --config Release

This builds two targets. fgui is the static library. fgui_demo is the preview window, the same menu from the screenshot above. The preview executable is build/fgui_demo.exe. (Visual Studio puts it in build/Release/fgui_demo.exe.) You need a Windows compiler and the Windows SDK, since the renderer is Direct3D 12 and the input is Win32.

A menu is a window container, a few group boxes, and the widgets inside them. Leave Position() off and FGUI places the widget. Children stack down the group. Group boxes tile across the window and wrap onto the next row. A button with no Size() grows to the width of its row. Animation() is optional. A widget already fades, scrolls, or slides from its constructor.

```cpp
auto window = std::make_shared<FGUI::CContainer>();
auto general = std::make_shared<FGUI::CContainer>();
auto enabled = std::make_shared<FGUI::CCheckBox>();
auto amount = std::make_shared<FGUI::CSlider>();
auto apply = std::make_shared<FGUI::CButton>();

FGUI::CBuilder ui;
ui.Widget(window).Title("Menu").Font("Tahoma", 12).Size(420, 280).Position(40, 40).Key(0x2D).State(true);
ui.Widget(general).Title("General").Font("Tahoma", 12, true).SpawnIn(window, false);
ui.Widget(enabled).Title("Enabled").Font("Tahoma", 12).State(true).SpawnIn(general, false);
ui.Widget(amount).Title("Amount").Font("Tahoma", 12).Range(0.f, 100.f).Value(35.f).SpawnIn(general, false);
ui.Widget(apply).Title("Apply").Font("Tahoma", 12, true).SpawnIn(general, false);
```

The color scheme lives in FGUI/config.hpp. Edit the defaults in that file, or set them from your own code. You do not need to open theme.hpp.

```cpp
FGUI::CONFIG.m_clrAccent = {106, 160, 246};
FGUI::CONFIG.m_clrWindow = {35, 35, 35};
FGUI::CONFIG.m_clrGroup = {42, 42, 42};
FGUI::CONFIG.m_clrField = {28, 28, 28};
FGUI::CONFIG.m_clrButton = {52, 52, 52};
FGUI::CONFIG.m_clrBorder = {70, 70, 70};
FGUI::CONFIG.m_clrText = {230, 230, 230};
FGUI::CONFIG.m_clrBackground = {25, 25, 25};
```

Accent is the highlight (checkboxes, sliders, scroll thumbs, selections). Window and group are the panel fills; they are drawn over the backdrop blur, so a lower alpha on those colors lets more of the blur through. Field, button, border, and text cover the controls. Background is the clear color behind the menu.

You can use FGUI without the game source. Externally, it is an overlay: Initialize(width, height, title) creates FGUI's own window, and you place that window over the game. Internally, your module runs inside the game and a hook drives both input and drawing. Hook IDXGISwapChain::Present and the game's window procedure. Present is the render call. The window procedure is the input call. Mouse buttons and keys still come from GetAsyncKeyState inside PullInput. The wheel does not, so the hooked procedure forwards it.

The backdrop blur screenshots the frame behind FGUI. BeginFrame takes that shot several times a second, keeps it in memory, and draws it under the widgets. The window and the group boxes blur that image. You do not pass a picture, and you do not hook Present for the blur. An external overlay and an internal module both do this, because both draw FGUI's own window over the game. Use a borderless game. Exclusive fullscreen does not capture, so the blur stays empty there. The shot is of the window under FGUI, not of the game's swap chain. A borderless Direct3D or Vulkan game can still come back black when Windows cannot print its frame.

The moving square in examples/d3d12_demo.cpp is only there so the preview has something behind the menu. It is not part of the library. On a game, the captured frame is the game.

FGUI presents its own swap chain inside EndFrame. The hooked Present runs that frame, then calls the game's Present. Do not pass the game window to Initialize. That window is already presenting.

```cpp
#define FGUI_IMPLEMENTATION
#include "FGUI/FGUI.hpp"

LRESULT CALLBACK HookedWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_MOUSEWHEEL)
		FGUI::INPUT.AddWheel(GET_WHEEL_DELTA_WPARAM(wparam));

	return CallWindowProcW(originalWndProc, window, message, wparam, lparam);
}

HRESULT STDMETHODCALLTYPE HookedPresent(IDXGISwapChain *swap, UINT sync, UINT flags)
{
	if (!ready)
	{
		FGUI::RENDER.Initialize(960, 640, L"FGUI");
		ready = true;
	}

	FGUI::RENDER.BeginFrame();
	menu->Render();
	FGUI::RENDER.EndFrame();
	return originalPresent(swap, sync, flags);
}
```

Define FGUI_IMPLEMENTATION in one source file. Link the fgui target. Call the original Present and the original window procedure after FGUI has handled the message.

***

If you find bugs or glitches feel free to visit the issues tab or report it on the Discord server. 
If you want to contribute, you can always make a pull request.
