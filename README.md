<p align="center">
  <img width="185" src="resources/repo/fgui_logo.png" alt="logo">
</p>

<p align="center">
    <a href="https://en.wikipedia.org/wiki/C%2B%2B"><img width="120" height="30" src="resources/repo/language.svg" alt="c++"></a>
    <a href="https://github.com/otvv/fgui/blob/master/LICENSE"><img width="120" height="30" src="resources/repo/license.svg" alt="mit"></a>
</p>

***

A object-oriented gui framework written in **C++**. This framework is mainly aimed towards game hacking, but you can use it for anything you feel suited.

* DirectX 12 and Vulkan renderer. FreeType is the font rasterizer.
* Win32 input for keys, mouse buttons, and cursor position. The host can also feed cursor, keys, and wheel itself.
* External overlay, or internal composite into a D3D12 or Vulkan swap chain.
* Extensive widget functionality.
* Builder pattern with auto placement. Widgets stack vertically. `Position()` keeps a manual spot. Group boxes tile across the window and wrap onto the next row. `Flow(HORIZONTAL)` uses that same wrap on any widget.
* Advanced widget scrolling system.
* Fade, scroll, and slide animations.
* Theming. You can easily theme FGUI by modifying `FGUI/config.hpp`.
* Built-in config system.
* CMake support. C++17. Builds the static library and the overlay demo.

You can visit the [wiki](https://github.com/otvv/fgui/wiki) page for widgets, function documentation and a how to setup guide.

![img1](resources/repo/fgui_default_layout.png)

## Build

Clone with submodules, then compile from the repository folder:

	git clone --recurse-submodules https://github.com/otvv/fgui.git
	cd fgui
	git submodule update --init dependencies/freetype dependencies/json
	cmake -S . -B build
	cmake --build build --config Release

This builds the `fgui` static library and, by default, `fgui_demo`. The default renderer is D3D12. Use `-DFGUI_RENDERER=VULKAN` for Vulkan; that path needs the SDK (`VULKAN_SDK`) for SPIR-V shaders. Use `-DFGUI_BUILD_DEMO=OFF` for a library-only build.

Run the demo: `build/fgui_demo.exe`. It uses `Inject::External` and draws a transparent overlay over the primary monitor work area. Press **Insert** to toggle the menu and **Escape** to quit. **Save** writes `fgui_demo.json`.

## Next

* [First Steps](https://github.com/otvv/fgui/wiki/First-Steps)
* [Building](https://github.com/otvv/fgui/wiki/Building)
* [Injection](https://github.com/otvv/fgui/wiki/Injection)
* [Platform files](https://github.com/otvv/fgui/wiki/Platform-Files)
* [Configs](https://github.com/otvv/fgui/wiki/Configs)
* [Color scheme](https://github.com/otvv/fgui/wiki/Color-Scheme)

`examples/demo.cpp` is the overlay demo.

***

If you find bugs or glitches feel free to visit the issues tab.
If you want to contribute, you can always make a pull request.

## AI disclosure

Parts of FGUI were written with AI assistance. If you do not feel comfortable using FGUI because of that, there is no problem in choosing not to use it.
