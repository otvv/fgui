<p align="center">
  <img width="185" src="resources/repo/fgui_logo.png" alt="logo">
</p>

<p align="center">
    <a href="https://en.wikipedia.org/wiki/C%2B%2B"><img width="120" height="30" src="resources/repo/language.svg" alt="c++"></a>
    <a href="https://github.com/otvv/fgui/blob/master/LICENSE"><img width="120" height="30" src="resources/repo/license.svg" alt="mit"></a>
</p>

***

A object-oriented gui framework written in **C++**. This framework is mainly aimed towards game hacking, but you can use it for anything you feel suited.

* Direct3D 12 or Vulkan renderer. The current tree builds on Windows.
* External overlay, or internal composite into a D3D12 or Vulkan swap chain.
* Auto placement, scrolling, JSON configs, and a public color scheme in `FGUI/config.hpp`.
* OS services live in small platform files so a later Linux port can replace them.

You can visit the [wiki](https://github.com/otvv/fgui/wiki) for setup, injection, widgets, platform files, and the public API.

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

## Menu

A menu is a window container, a few group boxes, and the widgets inside them. Leave `Position()` off and FGUI places the widget. Define `FGUI_IMPLEMENTATION` in one source file and link the `fgui` target.

```cpp
#define FGUI_IMPLEMENTATION
#include "FGUI/FGUI.hpp"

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

## Next

* [First Steps](https://github.com/otvv/fgui/wiki/First-Steps)
* [Building](https://github.com/otvv/fgui/wiki/Building)
* [Injection](https://github.com/otvv/fgui/wiki/Injection)
* [Platform files](https://github.com/otvv/fgui/wiki/Platform-Files)
* [Configs](https://github.com/otvv/fgui/wiki/Configs)
* [Color scheme](https://github.com/otvv/fgui/wiki/Color-Scheme)

`examples/demo.cpp` is the overlay demo.

***

If you find bugs or glitches feel free to visit the issues tab or report it on the Discord server.
If you want to contribute, you can always make a pull request.
