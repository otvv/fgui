//
// FGUI - GPU renderer (D3D12 or Vulkan)
//

#ifndef FGUI_RENDERER_HH
#define FGUI_RENDERER_HH

#include "font_library.hpp"
#include "renderer_config.hpp"
#include "../internal/definitions.hpp"

#include <cstdint>
#include <memory>
#include <string>

#if defined(FGUI_RENDERER_VULKAN)
#include <vulkan/vulkan.h>
#endif

namespace FGUI
{
  namespace UiDraw
  {
    struct Gpu;
  }

  class CRenderer
  {
  public:
    CRenderer();
    ~CRenderer();

    CRenderer(const CRenderer &) = delete;
    CRenderer &operator=(const CRenderer &) = delete;

    void Resize(unsigned int width, unsigned int height);

#if defined(FGUI_RENDERER_D3D12)
    struct D3D12AttachInfo
    {
      void *device = nullptr;
      void *queue = nullptr;
      void *swapchain = nullptr;
      unsigned int width = 1;
      unsigned int height = 1;
    };

    bool Initialize(void *window);
    bool AttachD3D12(const D3D12AttachInfo &info);
    void SetBackBufferIndex(std::uint32_t index);
#endif

#if defined(FGUI_RENDERER_VULKAN)
    struct VulkanAttachInfo
    {
      VkInstance instance = VK_NULL_HANDLE;
      VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
      VkDevice device = VK_NULL_HANDLE;
      VkQueue graphicsQueue = VK_NULL_HANDLE;
      std::uint32_t graphicsQueueFamily = 0;
      VkFormat swapchainFormat = VK_FORMAT_B8G8R8A8_UNORM;
      VkSwapchainKHR swapchain = VK_NULL_HANDLE;
      std::uint32_t swapchainImageCount = 0;
      const VkImage *swapchainImages = nullptr;
      const VkImageView *swapchainImageViews = nullptr;
      VkExtent2D extent = {1, 1};
    };

    bool Initialize(void *window, int width, int height);
    bool AttachVulkan(const VulkanAttachInfo &info);
    void SetSwapchainImage(std::uint32_t index);
#endif

    void Shutdown();

    void BeginFrame(COLOR clear = COLOR(0, 0, 0, 0));
    void EndFrame();

    void PushClip(int x, int y, int width, int height);
    void PopClip();

    void CreateFont(FONT &font, const std::string &family, int size, bool bold = false, int flags = static_cast<int>(FONT_FLAG::NONE));
    DIMENSION GetScreenSize() const;
    DIMENSION GetTextSize(FONT font, const std::string &text);
    void Rectangle(int x, int y, int width, int height, COLOR color);
    void Outline(int x, int y, int width, int height, COLOR color);
    void Gradient(int x, int y, int width, int height, COLOR first, COLOR second, bool horizontal);
    void RoundedRectangle(int x, int y, int width, int height, int radius, COLOR color, bool glass = false, int corners = 0);
    void RoundedGradient(int x, int y, int width, int height, int radius, COLOR first, COLOR second, bool horizontal, bool glass = false, int corners = 0);
    void Line(int x1, int y1, int x2, int y2, COLOR color);
    void Text(int x, int y, FONT font, COLOR color, const std::string &text);

  private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    UiDraw::Gpu *DrawGpu();
  };

  inline CRenderer RENDER;

} // namespace FGUI

#endif // FGUI_RENDERER_HH
