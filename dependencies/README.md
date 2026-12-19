# Third-party sources

## FreeType (`freetype/`)

Official mirror: [github.com/freetype/freetype](https://github.com/freetype/freetype)

Pinned to **VER-2-15-0**. CMake builds this copy by default (`FGUI_USE_BUNDLED_FREETYPE=ON`). Set `FGUI_USE_BUNDLED_FREETYPE=OFF` to use a system or package-manager FreeType via `find_package(Freetype)`.

## JSON for Modern C++ (`json/`)

Official repository: [github.com/nlohmann/json](https://github.com/nlohmann/json)

Pinned to **v3.12.0**. FGUI includes `single_include/nlohmann/json.hpp` from this submodule.

Clone FGUI with submodules:

```bash
git clone --recurse-submodules https://github.com/otvv/fgui.git
```

If you already cloned the repo:

```bash
git submodule update --init dependencies/freetype dependencies/json
```
