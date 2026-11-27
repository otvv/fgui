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
	* Built-in Win32 input. (Mouse, mouse wheel, and virtual keys.)
	* Experimental backdrop blur support for both window Container and GroupBoxes .
	* Advanced scrolling support. (Containers, GroupBoxes, ComboBoxes, MultiBoxes, ListBoxes and TabPanels).
	* Added more functionality to labels and buttons such as the ability to navigate to parts of the menu with another widget. (See HREF.)
	(Search functionality will be added in the future.)
	* It comes with a built-in config system. (The library is using json (https://github.com/nlohmann/json) as a file parser.)
	* CMake support. (C++17. It builds the static library and the demo window.)

You can visit the [wiki (not ready yet)](https://github.com/otvv/fgui/wiki) page for widgets, function documentation and a how to setup guide.

![img1](resources/repo/fgui_default_layout.png)

To compile it, open a terminal in the repository folder and run: (the content bellow will be moved to the wiki at a later time)

	cmake -S . -B build
	cmake --build build --config Release

This builds two targets. fgui is the static library. fgui_demo is the preview window, the same menu from the screenshot below. The preview executable is build/fgui_demo.exe. (Visual Studio puts it in build/Release/fgui_demo.exe.) You need a Windows compiler and the Windows SDK, since the renderer is Direct3D 12 and the input is Win32.

You can use FGUI without the game source. Externally, it is an overlay: Initialize(width, height, title) creates FGUI's own window, and you place that window over the game. The preview in examples/d3d12_demo.cpp is that window. Internally, your module runs inside the game and a hook drives both input and drawing. Hook IDXGISwapChain::Present and the game's window procedure. Present is the render call. The window procedure is the input call. Mouse buttons and keys still come from GetAsyncKeyState inside PullInput. The wheel does not, so the hooked procedure forwards it.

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
