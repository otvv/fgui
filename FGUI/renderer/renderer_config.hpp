//
// FGUI - renderer backend selection
//

#ifndef FGUI_RENDERER_CONFIG_HH
#define FGUI_RENDERER_CONFIG_HH

#if defined(FGUI_RENDERER_D3D12) && defined(FGUI_RENDERER_VULKAN)
#error Define only one of FGUI_RENDERER_D3D12 or FGUI_RENDERER_VULKAN.
#endif

#if !defined(FGUI_RENDERER_D3D12) && !defined(FGUI_RENDERER_VULKAN)
#define FGUI_RENDERER_D3D12 1
#endif

#if defined(FGUI_RENDERER_D3D12) && !defined(_WIN32)
#error FGUI_RENDERER_D3D12 is only supported on Windows.
#endif

#endif // FGUI_RENDERER_CONFIG_HH