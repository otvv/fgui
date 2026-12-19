//
// FGUI - injection entry points (external overlay + internal composite)
//

#ifndef FGUI_INJECT_HH
#define FGUI_INJECT_HH

#include "../renderer/renderer_config.hpp"

#include <cstdint>
#include <functional>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#if defined(FGUI_RENDERER_VULKAN)
#include <vulkan/vulkan.h>
#endif

#if defined(FGUI_RENDERER_D3D12)
struct ID3D12Device;
struct ID3D12CommandQueue;
struct IDXGISwapChain;
#endif

namespace FGUI
{
  namespace Inject
  {
    // Topmost overlay window with its own swap chain.
    namespace External
    {
      bool Initialize(HWND gameWindow);
      void OnMouseWheel(std::uintptr_t wheelWparam);
      void Frame(const std::function<void()> &drawUi);
      void Shutdown();

      HWND OverlayWindow();
    } // namespace External

    // Composite into the game's back buffer.
    namespace Internal
    {
#if defined(FGUI_RENDERER_VULKAN)
      struct SwapchainInfo
      {
        VkInstance instance = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkDevice device = VK_NULL_HANDLE;
        VkQueue graphicsQueue = VK_NULL_HANDLE;
        std::uint32_t graphicsQueueFamily = 0;
        VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
        std::uint32_t imageCount = 0;
        const VkImage *images = nullptr;
        const VkImageView *imageViews = nullptr;
        std::uint32_t width = 1;
        std::uint32_t height = 1;
      };
#endif

#if defined(FGUI_RENDERER_D3D12)
      struct D3D12SwapchainInfo
      {
        ID3D12Device *device = nullptr;
        ID3D12CommandQueue *queue = nullptr;
        IDXGISwapChain *swapchain = nullptr;
        std::uint32_t width = 1;
        std::uint32_t height = 1;
      };
#endif

      bool Initialize(HWND gameWindow);

#if defined(FGUI_RENDERER_VULKAN)
      bool OnSwapchain(const SwapchainInfo &info);
#endif

#if defined(FGUI_RENDERER_D3D12)
      bool OnSwapchain(const D3D12SwapchainInfo &info);
#endif

      void Frame(std::uint32_t swapchainImageIndex, const std::function<void()> &drawUi);

      inline void Frame(const std::function<void()> &drawUi)
      {
        Frame(0, drawUi);
      }

      void OnMouseWheel(std::uintptr_t wheelWparam);
      void Shutdown();
    } // namespace Internal

  } // namespace Inject
} // namespace FGUI

#endif // FGUI_INJECT_HH
