cmake_minimum_required(VERSION 3.16)
project(fgui LANGUAGES C CXX)

if(NOT WIN32)
  message(FATAL_ERROR "This tree currently builds on Windows only. Vulkan remains available as a renderer.")
endif()

option(FGUI_USE_BUNDLED_FREETYPE "Build FreeType from dependencies/freetype submodule" ON)
option(FGUI_BUILD_DEMO "Build fgui_demo overlay" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(FGUI_RENDERER "D3D12" CACHE STRING "FGUI renderer backend: D3D12 or VULKAN")
string(TOUPPER "${FGUI_RENDERER}" FGUI_RENDERER)

set(FGUI_SOURCES
  FGUI/inject/inject.cpp
  FGUI/input/input.cpp
  FGUI/input/input_win32.cpp
  FGUI/platform_win32.cpp
  FGUI/renderer/font_library.cpp
  FGUI/renderer/ui_draw.cpp
  FGUI/renderer/renderer_api.cpp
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

if(FGUI_RENDERER STREQUAL "D3D12")
  list(APPEND FGUI_SOURCES FGUI/renderer/d3d12.cpp)
elseif(FGUI_RENDERER STREQUAL "VULKAN")
  list(APPEND FGUI_SOURCES FGUI/renderer/vulkan.cpp)
else()
  message(FATAL_ERROR "Unknown FGUI_RENDERER: ${FGUI_RENDERER}")
endif()

add_library(fgui STATIC ${FGUI_SOURCES})
target_include_directories(fgui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

set(FGUI_JSON_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/json/single_include/nlohmann/json.hpp")
if(NOT EXISTS "${FGUI_JSON_HEADER}")
  message(FATAL_ERROR
    "dependencies/json is missing. "
    "Run: git submodule update --init dependencies/json")
endif()
target_include_directories(fgui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/dependencies/json/single_include)

set(FGUI_FREETYPE_SUBMODULE "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/freetype")
if(FGUI_USE_BUNDLED_FREETYPE AND EXISTS "${FGUI_FREETYPE_SUBMODULE}/CMakeLists.txt")
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
  add_subdirectory("${FGUI_FREETYPE_SUBMODULE}" "${CMAKE_BINARY_DIR}/freetype" EXCLUDE_FROM_ALL)
  target_link_libraries(fgui PUBLIC freetype)
elseif(FGUI_USE_BUNDLED_FREETYPE)
  message(FATAL_ERROR
    "FGUI_USE_BUNDLED_FREETYPE is ON but dependencies/freetype is missing. "
    "Run: git submodule update --init dependencies/freetype")
else()
  find_package(Freetype REQUIRED)
  if(TARGET Freetype::Freetype)
    target_link_libraries(fgui PUBLIC Freetype::Freetype)
  else()
    target_include_directories(fgui PUBLIC ${FREETYPE_INCLUDE_DIRS})
    target_link_libraries(fgui PUBLIC ${FREETYPE_LIBRARIES})
  endif()
endif()

if(FGUI_RENDERER STREQUAL "D3D12")
  target_compile_definitions(fgui PUBLIC FGUI_RENDERER_D3D12=1)
  target_link_libraries(fgui PUBLIC d3d12 dxgi d3dcompiler dcomp user32 shell32)

  set(FGUI_HLSL_FILE ${CMAKE_CURRENT_SOURCE_DIR}/FGUI/renderer/shaders/ui.hlsl)
  set(FGUI_HLSL_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/fgui_shaders)
  set(FGUI_HLSL_HPP ${FGUI_HLSL_GEN_DIR}/ui_hlsl.hpp)
  file(MAKE_DIRECTORY ${FGUI_HLSL_GEN_DIR})
  add_custom_command(
    OUTPUT ${FGUI_HLSL_HPP}
    COMMAND ${CMAKE_COMMAND}
      -DFGUI_HLSL_FILE=${FGUI_HLSL_FILE}
      -DFGUI_HLSL_HPP=${FGUI_HLSL_HPP}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_hlsl.cmake
    DEPENDS ${FGUI_HLSL_FILE} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_hlsl.cmake
    COMMENT "Embedding FGUI D3D12 UI shader"
  )
  add_custom_target(fgui_hlsl DEPENDS ${FGUI_HLSL_HPP})
  add_dependencies(fgui fgui_hlsl)
  target_include_directories(fgui PRIVATE ${FGUI_HLSL_GEN_DIR})
endif()

if(FGUI_RENDERER STREQUAL "VULKAN")
  target_compile_definitions(fgui PUBLIC FGUI_RENDERER_VULKAN=1)
  find_package(Vulkan REQUIRED)
  target_link_libraries(fgui PUBLIC Vulkan::Vulkan user32 gdi32 dwmapi)

  set(FGUI_SHADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/FGUI/renderer/shaders)
  set(FGUI_SPIRV_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/fgui_shaders)
  file(MAKE_DIRECTORY ${FGUI_SPIRV_GEN_DIR})

  find_program(FGUI_GLSLC glslc HINTS $ENV{VULKAN_SDK}/Bin)
  find_program(FGUI_GLSLANG glslangValidator HINTS $ENV{VULKAN_SDK}/Bin)

  set(FGUI_VERT_SPV ${FGUI_SPIRV_GEN_DIR}/ui.vert.spv)
  set(FGUI_FRAG_SPV ${FGUI_SPIRV_GEN_DIR}/ui.frag.spv)

  if(FGUI_GLSLC OR FGUI_GLSLANG)
    if(FGUI_GLSLC)
      add_custom_command(
        OUTPUT ${FGUI_VERT_SPV} ${FGUI_FRAG_SPV}
        COMMAND ${FGUI_GLSLC} ${FGUI_SHADER_DIR}/ui.vert -o ${FGUI_VERT_SPV}
        COMMAND ${FGUI_GLSLC} ${FGUI_SHADER_DIR}/ui.frag -o ${FGUI_FRAG_SPV}
        DEPENDS ${FGUI_SHADER_DIR}/ui.vert ${FGUI_SHADER_DIR}/ui.frag
        COMMENT "Compiling FGUI UI shaders to SPIR-V"
      )
    else()
      add_custom_command(
        OUTPUT ${FGUI_VERT_SPV} ${FGUI_FRAG_SPV}
        COMMAND ${FGUI_GLSLANG} -V ${FGUI_SHADER_DIR}/ui.vert -o ${FGUI_VERT_SPV}
        COMMAND ${FGUI_GLSLANG} -V ${FGUI_SHADER_DIR}/ui.frag -o ${FGUI_FRAG_SPV}
        DEPENDS ${FGUI_SHADER_DIR}/ui.vert ${FGUI_SHADER_DIR}/ui.frag
        COMMENT "Compiling FGUI UI shaders to SPIR-V"
      )
    endif()
    add_custom_target(fgui_shaders DEPENDS ${FGUI_VERT_SPV} ${FGUI_FRAG_SPV})
    add_dependencies(fgui fgui_shaders)
    target_compile_definitions(fgui PUBLIC FGUI_UI_SPIRV_SOURCE_DIR="${FGUI_SPIRV_GEN_DIR}")
  else()
    message(WARNING "glslc/glslangValidator not found; set VULKAN_SDK and reconfigure, or place ui.vert.spv and ui.frag.spv in ${FGUI_SPIRV_GEN_DIR}")
  endif()
endif()

if(FGUI_BUILD_DEMO)
  add_executable(fgui_demo
    examples/demo.cpp
    examples/demo_render_host.cpp
    examples/demo_win32_entry.cpp)
  set_target_properties(fgui_demo PROPERTIES WIN32_EXECUTABLE TRUE)
  target_link_libraries(fgui_demo PRIVATE fgui)
  target_include_directories(fgui_demo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples)

  if(FGUI_RENDERER STREQUAL "D3D12")
    target_compile_definitions(fgui_demo PRIVATE FGUI_RENDERER_D3D12=1)
  endif()
  if(FGUI_RENDERER STREQUAL "VULKAN")
    target_compile_definitions(fgui_demo PRIVATE FGUI_RENDERER_VULKAN=1)
  endif()
endif()