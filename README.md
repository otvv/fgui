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

You can visit the [wiki](https://github.com/otvv/fgui/wiki) page for widgets, function documentation and a how to setup guide.

![img1](resources/repo/fgui_default_layout.png)

***

If you find bugs or glitches feel free to visit the issues tab. 
If you want to contribute, you can always make a pull request.
