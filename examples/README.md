# Examples

## `fgui_demo`

`demo.cpp`, `demo_render_host.cpp`, and `demo_win32_entry.cpp` build the overlay demo.

The demo calls `Inject::External::Initialize(GetDesktopWindow())`, draws a transparent overlay, and renders the menu from `examples/demo.cpp`. Insert toggles the window. Escape quits. Save writes `fgui_demo.json` in the working directory; the next launch loads that file when it exists.
