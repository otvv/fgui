<p align="center">
  <img width="185" src="resources/repo/fgui_logo.png" alt="logo">
</p>

<p align="center">
    <a href="https://en.wikipedia.org/wiki/C%2B%2B"><img width="120" height="30" src="resources/repo/language.svg" alt="c++"></a>
    <a href="https://github.com/otvv/fgui/blob/master/LICENSE"><img width="120" height="30" src="resources/repo/license.svg" alt="mit"></a>
</p>

***

A multiplatform object-oriented gui framework written in **C++**. This framework is mainly aimed towards game hacking, but you can use it for anything.

	* Built-in Direct3D 12 renderer.
	* Built-in Win32 input. (Mouse, mouse wheel, and virtual keys.)
	* Backdrop blur on the window and on group boxes.
	* Advanced scrolling when items and widgets overflow on group boxes, dropdowns, and windows.
	* Link labels can open the default browser or jump to a tab. (See HREF.)
	* It comes with a built-in config system. (The library is using json (https://github.com/nlohmann/json) as a file parser.)
	* CMake support. (C++17. It builds the static library and the preview window.)

You can visit the [wiki (currently under construction)](https://github.com/otvv/fgui/wiki) page for widgets, function documentation and a how to setup guide.

To compile it, open a terminal in the repository folder and run:

	cmake -S . -B build
	cmake --build build --config Release

This builds two targets. fgui is the static library. fgui_demo is the preview window, the same menu from the screenshot below. The preview executable is build/fgui_demo.exe. (Visual Studio puts it in build/Release/fgui_demo.exe.) You need a Windows compiler and the Windows SDK, since the renderer is Direct3D 12 and the input is Win32.

To use the library in a game, link fgui and define FGUI_IMPLEMENTATION in one source file. The preview does this in examples/d3d12_demo.cpp. A game does the same draw, on the game window:

	#define FGUI_IMPLEMENTATION
	#include "FGUI/FGUI.hpp"

	FGUI::RENDER.Initialize(gameWindow);

	FGUI::RENDER.BeginFrame();
	window->Render();
	FGUI::RENDER.EndFrame();

Hook the window procedure, not IDXGISwapChain::Present. Present stays with the game. FGUI owns its device and presents its own swap chain inside EndFrame, so Initialize(HWND) wants a window that is not already presenting. Mouse buttons and keys do not need a hook. PullInput reads them with GetAsyncKeyState. The wheel does not. Subclass the game window with SetWindowLongPtrW (GWLP_WNDPROC) and forward the wheel, the same way an ImGui Win32 backend forwards messages:

	if (message == WM_MOUSEWHEEL)
		FGUI::INPUT.AddWheel(GET_WHEEL_DELTA_WPARAM(wparam));

Forward WM_SIZE to FGUI::RENDER.Resize, then call the original window procedure. Call the original procedure for every other message.

![img1](resources/repo/fgui_default_layout.png)

If you find bugs or glitches feel free to visit the issues tab or report it on the Discord server. 
If you want to contribute, you can always make a pull request.
