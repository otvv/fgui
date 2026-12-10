cmake_minimum_required(VERSION 3.16)
project(fgui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(fgui STATIC
  FGUI/renderer/d3d12.cpp
  FGUI/input/input.cpp
  FGUI/misc/overlay.cpp
  FGUI/widgets/widgets.cpp
  FGUI/widgets/button.cpp
  FGUI/widgets/checkbox.cpp
  FGUI/widgets/colorpicker.cpp
  FGUI/widgets/combobox.cpp
  FGUI/widgets/container.cpp
  FGUI/widgets/itemselector.cpp
  FGUI/widgets/keybinder.cpp
  FGUI/widgets/label.cpp
  FGUI/widgets/listbox.cpp
  FGUI/widgets/multibox.cpp
  FGUI/widgets/slider.cpp
  FGUI/widgets/tabpanel.cpp
  FGUI/widgets/textbox.cpp
)

target_include_directories(fgui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(WIN32)
  target_link_libraries(fgui PUBLIC d3d12 dxgi d3dcompiler dwrite user32 gdi32 shell32)
endif()

add_executable(fgui_demo WIN32 examples/d3d12_demo.cpp)
target_link_libraries(fgui_demo PRIVATE fgui)
