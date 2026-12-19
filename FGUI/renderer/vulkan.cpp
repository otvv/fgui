//
// FGUI - Vulkan renderer (multiplatform)
//

#if defined(FGUI_RENDERER_VULKAN)

#include "renderer.hpp"
#include "ui_cpu.hpp"
#include "ui_draw.hpp"
#include "ui_spirv.hpp"
#include "font_library.hpp"
#include "../internal/definitions.hpp"
#include "../input/input.hpp"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef CreateFont
#undef CreateFont
#endif
#endif

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <functional>
#include <vector>

namespace FGUI
{
  namespace
  {
    constexpr int kFrames = 2;
    constexpr int kDescriptorSlots = UiCpu::kMaxPages + 1;
    constexpr VkDeviceSize kStagingSize = 64ull * 1024ull * 1024ull;

    using Vertex = UiCpu::Vertex;

    struct PushConstants
    {
      float screen[2];
    };

    struct GpuTexture
    {
      VkImage image = VK_NULL_HANDLE;
      VkDeviceMemory memory = VK_NULL_HANDLE;
      VkImageView view = VK_NULL_HANDLE;
      VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
    };

    bool VkOk(VkResult result)
    {
      return result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR;
    }

    std::uint32_t FindMemoryType(VkPhysicalDevice physicalDevice, std::uint32_t filter, VkMemoryPropertyFlags properties)
    {
      VkPhysicalDeviceMemoryProperties props = {};
      vkGetPhysicalDeviceMemoryProperties(physicalDevice, &props);
      for (std::uint32_t i = 0; i < props.memoryTypeCount; ++i)
      {
        if ((filter & (1u << i)) && (props.memoryTypes[i].propertyFlags & properties) == properties)
        {
          return i;
        }
      }
      return UINT32_MAX;
    }

    void DestroyTexture(VkDevice device, GpuTexture &tex)
    {
      if (tex.view)
      {
        vkDestroyImageView(device, tex.view, nullptr);
        tex.view = VK_NULL_HANDLE;
      }
      if (tex.image)
      {
        vkDestroyImage(device, tex.image, nullptr);
        tex.image = VK_NULL_HANDLE;
      }
      if (tex.memory)
      {
        vkFreeMemory(device, tex.memory, nullptr);
        tex.memory = VK_NULL_HANDLE;
      }
      tex.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    }
  } // namespace

  struct CRenderer::Impl
  {
    UiDraw::Gpu draw;
    bool attached = false;
    bool ownsSwapchain = false;
    bool ownsDevice = false;

    unsigned int width = 0;
    unsigned int height = 0;
    std::uint32_t frameIndex = 0;
    std::uint32_t swapImageIndex = 0;
    std::uint32_t vertexCursor = 0;

    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    std::uint32_t graphicsFamily = 0;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapFormat = VK_FORMAT_B8G8R8A8_UNORM;
    std::vector<VkImage> swapImages;
    std::vector<VkImageView> swapViews;
    std::vector<VkFramebuffer> swapFramebuffers;
    bool usingExternalSwapViews = false;

    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorLayout = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    std::array<VkDescriptorSet, kDescriptorSlots> descriptorSets{};

    GpuTexture white{};
    std::vector<GpuTexture> pageTextures;

    VkBuffer vertexBuffers[kFrames]{};
    VkDeviceMemory vertexMemory[kFrames]{};
    std::uint8_t *vertexMapped[kFrames]{};

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    void *stagingMapped = nullptr;

    VkCommandPool commandPools[kFrames]{};
    VkCommandBuffer commandBuffers[kFrames]{};
    VkFence fences[kFrames]{};
    VkSemaphore imageAvailable[kFrames]{};
    VkSemaphore renderFinished[kFrames]{};
    VkCommandPool uploadPool = VK_NULL_HANDLE;
    VkCommandBuffer uploadCommand = VK_NULL_HANDLE;
    VkFence uploadFence = VK_NULL_HANDLE;

    bool CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer &buffer, VkDeviceMemory &memory, void **mapped = nullptr);
    bool CreateImage2D(int w, int h, VkFormat format, VkImageUsageFlags usage, GpuTexture &out);
    void TransitionImage(VkCommandBuffer cmd, VkImage image, VkImageLayout &layout, VkImageLayout newLayout, VkAccessFlags srcAccess, VkAccessFlags dstAccess, VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage);
    void CopyBufferToImage(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, int w, int h, GpuTexture &tex);
    bool SubmitOneShot(std::function<void(VkCommandBuffer)> record);
    void WaitIdle();
    void WaitFrame(std::uint32_t frame);

    bool PickPhysicalDevice();
    bool CreateLogicalDevice(const char *const *extraExtensions, std::uint32_t extraCount);
    bool CreateSwapchain();
    void DestroySwapchain();
    bool CreateRenderPass();
    bool CreateFramebuffers();
    bool CreatePipeline();
    bool CreateDescriptors();
    bool UpdateDescriptor(int slot, const GpuTexture &tex);
    bool CreateWhite();
    bool CreatePageTexture(std::size_t pageIndex);
    void UploadDirty();
    void Flush();
    void UseSrv(int srv);
    void ApplyScissor(const UiCpu::ClipRect &rect);
    void WireDrawCallbacks();

#if defined(_WIN32)
    bool InitFromWin32Window(HWND hwnd, int winW, int winH);
#endif
    bool InitAttached(const VulkanAttachInfo &info);
    void DestroySurfaceSwap();
    void DestroyDeviceOwned();
    void TeardownGpu();
  };

  bool CRenderer::Impl::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer &buffer, VkDeviceMemory &memory, void **mapped)
  {
    VkBufferCreateInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (!VkOk(vkCreateBuffer(device, &info, nullptr, &buffer)))
    {
      return false;
    }

    VkMemoryRequirements req = {};
    vkGetBufferMemoryRequirements(device, buffer, &req);
    const std::uint32_t type = FindMemoryType(physicalDevice, req.memoryTypeBits, properties);
    if (type == UINT32_MAX)
    {
      return false;
    }

    VkMemoryAllocateInfo alloc = {};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = type;
    if (!VkOk(vkAllocateMemory(device, &alloc, nullptr, &memory)))
    {
      return false;
    }

    vkBindBufferMemory(device, buffer, memory, 0);
    if (mapped)
    {
      vkMapMemory(device, memory, 0, size, 0, mapped);
    }
    return true;
  }

  bool CRenderer::Impl::CreateImage2D(int w, int h, VkFormat format, VkImageUsageFlags usage, GpuTexture &out)
  {
    DestroyTexture(device, out);

    VkImageCreateInfo imageInfo = {};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent = {static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = format;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = usage;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    if (!VkOk(vkCreateImage(device, &imageInfo, nullptr, &out.image)))
    {
      return false;
    }

    VkMemoryRequirements req = {};
    vkGetImageMemoryRequirements(device, out.image, &req);
    const std::uint32_t type = FindMemoryType(physicalDevice, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type == UINT32_MAX)
    {
      return false;
    }

    VkMemoryAllocateInfo alloc = {};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = type;
    if (!VkOk(vkAllocateMemory(device, &alloc, nullptr, &out.memory)))
    {
      return false;
    }
    vkBindImageMemory(device, out.image, out.memory, 0);

    VkImageViewCreateInfo viewInfo = {};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = out.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    if (!VkOk(vkCreateImageView(device, &viewInfo, nullptr, &out.view)))
    {
      return false;
    }

    out.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    return true;
  }

  void CRenderer::Impl::TransitionImage(VkCommandBuffer cmd, VkImage image, VkImageLayout &layout, VkImageLayout newLayout, VkAccessFlags srcAccess, VkAccessFlags dstAccess, VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage)
  {
    if (layout == newLayout)
    {
      return;
    }

    VkImageMemoryBarrier barrier = {};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = layout;
    barrier.newLayout = newLayout;
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    layout = newLayout;
  }

  void CRenderer::Impl::CopyBufferToImage(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, int w, int h, GpuTexture &tex)
  {
    TransitionImage(cmd, tex.image, tex.layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

    VkBufferImageCopy region = {};
    region.bufferOffset = offset;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent = {static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), 1};
    vkCmdCopyBufferToImage(cmd, buffer, tex.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    TransitionImage(cmd, tex.image, tex.layout, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  }

  bool CRenderer::Impl::SubmitOneShot(std::function<void(VkCommandBuffer)> record)
  {
    if (!uploadCommand || !uploadFence)
    {
      return false;
    }

    vkWaitForFences(device, 1, &uploadFence, VK_TRUE, UINT64_MAX);
    vkResetFences(device, 1, &uploadFence);

    vkResetCommandBuffer(uploadCommand, 0);
    VkCommandBufferBeginInfo begin = {};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!VkOk(vkBeginCommandBuffer(uploadCommand, &begin)))
    {
      return false;
    }

    record(uploadCommand);

    if (!VkOk(vkEndCommandBuffer(uploadCommand)))
    {
      return false;
    }

    VkSubmitInfo submit = {};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &uploadCommand;

    if (!VkOk(vkQueueSubmit(graphicsQueue, 1, &submit, uploadFence)))
    {
      return false;
    }

    vkWaitForFences(device, 1, &uploadFence, VK_TRUE, UINT64_MAX);
    return true;
  }

  void CRenderer::Impl::WaitIdle()
  {
    if (device)
    {
      vkDeviceWaitIdle(device);
    }
  }

  void CRenderer::Impl::WaitFrame(std::uint32_t frame)
  {
    if (fences[frame])
    {
      vkWaitForFences(device, 1, &fences[frame], VK_TRUE, UINT64_MAX);
    }
  }

  bool CRenderer::Impl::PickPhysicalDevice()
  {
    std::uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (count == 0)
    {
      return false;
    }

    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance, &count, devices.data());

    for (VkPhysicalDevice candidate : devices)
    {
      std::uint32_t queueCount = 0;
      vkGetPhysicalDeviceQueueFamilyProperties(candidate, &queueCount, nullptr);
      std::vector<VkQueueFamilyProperties> queues(queueCount);
      vkGetPhysicalDeviceQueueFamilyProperties(candidate, &queueCount, queues.data());

      std::uint32_t graphics = UINT32_MAX;
      for (std::uint32_t i = 0; i < queueCount; ++i)
      {
        VkBool32 present = VK_FALSE;
        if (surface)
        {
          vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface, &present);
        }
        if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (!surface || present))
        {
          graphics = i;
          break;
        }
      }

      if (graphics == UINT32_MAX)
      {
        continue;
      }

      physicalDevice = candidate;
      graphicsFamily = graphics;
      return true;
    }

    return false;
  }

  bool CRenderer::Impl::CreateLogicalDevice(const char *const *extraExtensions, std::uint32_t extraCount)
  {
    const float priority = 1.f;
    VkDeviceQueueCreateInfo queueInfo = {};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = graphicsFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    std::vector<const char *> extensions;
    extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    for (std::uint32_t i = 0; i < extraCount; ++i)
    {
      extensions.push_back(extraExtensions[i]);
    }

    VkPhysicalDeviceFeatures features = {};

    VkDeviceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = 1;
    createInfo.pQueueCreateInfos = &queueInfo;
    createInfo.pEnabledFeatures = &features;
    createInfo.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();

    if (!VkOk(vkCreateDevice(physicalDevice, &createInfo, nullptr, &device)))
    {
      return false;
    }

    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
    return true;
  }

  bool CRenderer::Impl::CreateSwapchain()
  {
    VkSurfaceCapabilitiesKHR caps = {};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &caps);

    std::uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats.data());

    swapFormat = VK_FORMAT_B8G8R8A8_UNORM;
    for (const VkSurfaceFormatKHR &fmt : formats)
    {
      if (fmt.format == VK_FORMAT_B8G8R8A8_UNORM)
      {
        swapFormat = fmt.format;
        break;
      }
    }

    if (caps.currentExtent.width != UINT32_MAX)
    {
      width = caps.currentExtent.width;
      height = caps.currentExtent.height;
    }

    std::uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount)
    {
      imageCount = caps.maxImageCount;
    }
    imageCount = std::max(imageCount, static_cast<std::uint32_t>(kFrames));

    VkSwapchainCreateInfoKHR info = {};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = surface;
    info.minImageCount = imageCount;
    info.imageFormat = swapFormat;
    info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    info.imageExtent = {std::max(width, 1u), std::max(height, 1u)};
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR)
    {
      info.compositeAlpha = VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR;
    }
    else if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR)
    {
      info.compositeAlpha = VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR;
    }
    else if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR)
    {
      info.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    }
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;

    if (!VkOk(vkCreateSwapchainKHR(device, &info, nullptr, &swapchain)))
    {
      return false;
    }

    std::uint32_t count = 0;
    vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr);
    swapImages.resize(count);
    vkGetSwapchainImagesKHR(device, swapchain, &count, swapImages.data());

    swapViews.resize(count);
    for (std::uint32_t i = 0; i < count; ++i)
    {
      VkImageViewCreateInfo viewInfo = {};
      viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
      viewInfo.image = swapImages[i];
      viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
      viewInfo.format = swapFormat;
      viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      viewInfo.subresourceRange.levelCount = 1;
      viewInfo.subresourceRange.layerCount = 1;
      if (!VkOk(vkCreateImageView(device, &viewInfo, nullptr, &swapViews[i])))
      {
        return false;
      }
    }

    draw.state.width = width;
    draw.state.height = height;
    ownsSwapchain = true;
    usingExternalSwapViews = false;
    return true;
  }

  void CRenderer::Impl::DestroySwapchain()
  {
    if (!device)
    {
      return;
    }

    for (VkFramebuffer fb : swapFramebuffers)
    {
      if (fb)
      {
        vkDestroyFramebuffer(device, fb, nullptr);
      }
    }
    swapFramebuffers.clear();

    if (ownsSwapchain && swapchain)
    {
      if (!usingExternalSwapViews)
      {
        for (VkImageView view : swapViews)
        {
          if (view)
          {
            vkDestroyImageView(device, view, nullptr);
          }
        }
      }
      swapViews.clear();
      vkDestroySwapchainKHR(device, swapchain, nullptr);
      swapchain = VK_NULL_HANDLE;
      swapImages.clear();
      ownsSwapchain = false;
    }
    else if (!usingExternalSwapViews)
    {
      for (VkImageView view : swapViews)
      {
        if (view && ownsDevice)
        {
          vkDestroyImageView(device, view, nullptr);
        }
      }
      swapViews.clear();
    }
  }

  bool CRenderer::Impl::CreateRenderPass()
  {
    VkAttachmentDescription color = {};
    color.format = swapFormat;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = ownsSwapchain ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = ownsSwapchain ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference ref = {};
    ref.attachment = 0;
    ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &ref;

    VkSubpassDependency dependency = {};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 1;
    info.pAttachments = &color;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 1;
    info.pDependencies = &dependency;

    if (renderPass)
    {
      vkDestroyRenderPass(device, renderPass, nullptr);
      renderPass = VK_NULL_HANDLE;
    }

    return VkOk(vkCreateRenderPass(device, &info, nullptr, &renderPass));
  }

  bool CRenderer::Impl::CreateFramebuffers()
  {
    for (VkFramebuffer fb : swapFramebuffers)
    {
      if (fb)
      {
        vkDestroyFramebuffer(device, fb, nullptr);
      }
    }
    swapFramebuffers.clear();

    swapFramebuffers.resize(swapViews.size());
    for (std::size_t i = 0; i < swapViews.size(); ++i)
    {
      VkFramebufferCreateInfo info = {};
      info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
      info.renderPass = renderPass;
      info.attachmentCount = 1;
      info.pAttachments = &swapViews[i];
      info.width = std::max(width, 1u);
      info.height = std::max(height, 1u);
      info.layers = 1;
      if (!VkOk(vkCreateFramebuffer(device, &info, nullptr, &swapFramebuffers[i])))
      {
        return false;
      }
    }
    return true;
  }

  bool CRenderer::Impl::CreateDescriptors()
  {
    if (sampler)
    {
      vkDestroySampler(device, sampler, nullptr);
      sampler = VK_NULL_HANDLE;
    }
    if (descriptorPool)
    {
      vkDestroyDescriptorPool(device, descriptorPool, nullptr);
      descriptorPool = VK_NULL_HANDLE;
    }
    if (descriptorLayout)
    {
      vkDestroyDescriptorSetLayout(device, descriptorLayout, nullptr);
      descriptorLayout = VK_NULL_HANDLE;
    }

    VkSamplerCreateInfo samplerInfo = {};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_NEAREST;
    samplerInfo.minFilter = VK_FILTER_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
    if (!VkOk(vkCreateSampler(device, &samplerInfo, nullptr, &sampler)))
    {
      return false;
    }

    VkDescriptorSetLayoutBinding binding = {};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo = {};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &binding;
    if (!VkOk(vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorLayout)))
    {
      return false;
    }

    VkDescriptorPoolSize poolSize = {};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = kDescriptorSlots;

    VkDescriptorPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = kDescriptorSlots;
    if (!VkOk(vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool)))
    {
      return false;
    }

    std::array<VkDescriptorSetLayout, kDescriptorSlots> layouts{};
    layouts.fill(descriptorLayout);

    VkDescriptorSetAllocateInfo allocInfo = {};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = descriptorPool;
    allocInfo.descriptorSetCount = kDescriptorSlots;
    allocInfo.pSetLayouts = layouts.data();
    if (!VkOk(vkAllocateDescriptorSets(device, &allocInfo, descriptorSets.data())))
    {
      return false;
    }

    return true;
  }

  bool CRenderer::Impl::UpdateDescriptor(int slot, const GpuTexture &tex)
  {
    if (slot < 0 || slot >= kDescriptorSlots || !tex.view)
    {
      return false;
    }

    VkDescriptorImageInfo imageInfo = {};
    imageInfo.sampler = sampler;
    imageInfo.imageView = tex.view;
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet write = {};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = descriptorSets[static_cast<std::size_t>(slot)];
    write.dstBinding = 0;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo = &imageInfo;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    return true;
  }

  bool CRenderer::Impl::CreatePipeline()
  {
    const std::vector<std::uint32_t> vertWords = UiSpirv::VertModule();
    const std::vector<std::uint32_t> fragWords = UiSpirv::FragModule();
    if (vertWords.empty() || fragWords.empty())
    {
      return false;
    }

    auto createModule = [&](const std::vector<std::uint32_t> &words, VkShaderModule &out) -> bool {
      VkShaderModuleCreateInfo info = {};
      info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
      info.codeSize = words.size() * sizeof(std::uint32_t);
      info.pCode = words.data();
      return VkOk(vkCreateShaderModule(device, &info, nullptr, &out));
    };

    VkShaderModule vert = VK_NULL_HANDLE;
    VkShaderModule frag = VK_NULL_HANDLE;
    if (!createModule(vertWords, vert) || !createModule(fragWords, frag))
    {
      if (vert)
      {
        vkDestroyShaderModule(device, vert, nullptr);
      }
      if (frag)
      {
        vkDestroyShaderModule(device, frag, nullptr);
      }
      return false;
    }

    if (pipeline)
    {
      vkDestroyPipeline(device, pipeline, nullptr);
      pipeline = VK_NULL_HANDLE;
    }
    if (pipelineLayout)
    {
      vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
      pipelineLayout = VK_NULL_HANDLE;
    }

    VkPushConstantRange push = {};
    push.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    push.offset = 0;
    push.size = sizeof(PushConstants);

    VkPipelineLayoutCreateInfo layoutInfo = {};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &push;
    if (!VkOk(vkCreatePipelineLayout(device, &layoutInfo, nullptr, &pipelineLayout)))
    {
      vkDestroyShaderModule(device, vert, nullptr);
      vkDestroyShaderModule(device, frag, nullptr);
      return false;
    }

    VkVertexInputBindingDescription binding = {};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrs[6] = {};
    attrs[0] = {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, x)};
    attrs[1] = {1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, u)};
    attrs[2] = {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, lx)};
    attrs[3] = {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, sx)};
    attrs[4] = {4, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, radius)};
    attrs[5] = {5, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(Vertex, color)};

    VkPipelineVertexInputStateCreateInfo vertexInput = {};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 6;
    vertexInput.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo assembly = {};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState = {};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic = {};
    dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = dynamicStates;

    VkPipelineRasterizationStateCreateInfo raster = {};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.f;

    VkPipelineMultisampleStateCreateInfo multisample = {};
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState blendAttachment = {};
    blendAttachment.blendEnable = VK_TRUE;
    blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo blend = {};
    blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &blendAttachment;

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";

    VkGraphicsPipelineCreateInfo pipeInfo = {};
    pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeInfo.stageCount = 2;
    pipeInfo.pStages = stages;
    pipeInfo.pVertexInputState = &vertexInput;
    pipeInfo.pInputAssemblyState = &assembly;
    pipeInfo.pViewportState = &viewportState;
    pipeInfo.pRasterizationState = &raster;
    pipeInfo.pMultisampleState = &multisample;
    pipeInfo.pColorBlendState = &blend;
    pipeInfo.pDynamicState = &dynamic;
    pipeInfo.layout = pipelineLayout;
    pipeInfo.renderPass = renderPass;
    pipeInfo.subpass = 0;

    const bool ok = VkOk(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipeline));

    vkDestroyShaderModule(device, vert, nullptr);
    vkDestroyShaderModule(device, frag, nullptr);
    return ok;
  }

  bool CRenderer::Impl::CreateWhite()
  {
    if (!CreateImage2D(1, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, white))
    {
      return false;
    }

    const std::uint8_t pixel[4] = {255, 255, 255, 255};
  if (!SubmitOneShot([&](VkCommandBuffer cmd) {
        std::memcpy(stagingMapped, pixel, 4);
        CopyBufferToImage(cmd, stagingBuffer, 0, 1, 1, white);
      }))
    {
      return false;
    }

    return UpdateDescriptor(0, white);
  }

  bool CRenderer::Impl::CreatePageTexture(std::size_t pageIndex)
  {
    if (pageIndex >= draw.state.pages.size())
    {
      return false;
    }

    if (pageTextures.size() <= pageIndex)
    {
      pageTextures.resize(pageIndex + 1);
    }

    GpuTexture &tex = pageTextures[pageIndex];
    if (tex.image)
    {
      return true;
    }

    if (!CreateImage2D(UiCpu::kAtlas, UiCpu::kAtlas, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, tex))
    {
      return false;
    }

    draw.state.pages[pageIndex].gpuReady = true;
    draw.state.pages[pageIndex].dirty = true;
    return UpdateDescriptor(draw.state.pages[pageIndex].srv, tex);
  }

  void CRenderer::Impl::UploadDirty()
  {
    bool dirty = false;
    for (const UiCpu::AtlasPage &page : draw.state.pages)
    {
      dirty = dirty || (page.dirty && page.gpuReady);
    }

    if (!dirty || !stagingBuffer)
    {
      return;
    }

    if (draw.state.inFrame)
    {
      Flush();
    }

    WaitIdle();

    SubmitOneShot([&](VkCommandBuffer cmd) {
      VkDeviceSize offset = 0;
      for (std::size_t i = 0; i < draw.state.pages.size(); ++i)
      {
        UiCpu::AtlasPage &page = draw.state.pages[i];
        if (!page.dirty || !page.gpuReady)
        {
          continue;
        }

        if (i >= pageTextures.size() || !pageTextures[i].image)
        {
          continue;
        }

        const VkDeviceSize size = static_cast<VkDeviceSize>(UiCpu::kAtlas) * UiCpu::kAtlas * 4ull;
        std::memcpy(static_cast<std::uint8_t *>(stagingMapped) + offset, page.pixels.data(), static_cast<std::size_t>(size));
        CopyBufferToImage(cmd, stagingBuffer, offset, UiCpu::kAtlas, UiCpu::kAtlas, pageTextures[i]);
        page.dirty = false;
        offset = (offset + size + 511ull) & ~511ull;
      }
    });
  }

  void CRenderer::Impl::UseSrv(int srv)
  {
    if (srv == draw.state.boundSrv)
    {
      return;
    }

    Flush();
    draw.state.boundSrv = srv;
  }

  void CRenderer::Impl::ApplyScissor(const UiCpu::ClipRect &rect)
  {
    if (!draw.state.inFrame)
    {
      return;
    }

    VkRect2D scissor = {};
    scissor.offset.x = rect.left;
    scissor.offset.y = rect.top;
    scissor.extent.width = static_cast<std::uint32_t>(std::max(0, rect.right - rect.left));
    scissor.extent.height = static_cast<std::uint32_t>(std::max(0, rect.bottom - rect.top));
    vkCmdSetScissor(commandBuffers[frameIndex], 0, 1, &scissor);
  }

  void CRenderer::Impl::WireDrawCallbacks()
  {
    draw.uploadDirty = [this] { UploadDirty(); };
    draw.flush = [this] { Flush(); };
    draw.useSrv = [this](int srv) { UseSrv(srv); };
    draw.createAtlasPage = [this](int pageIndex) {
      if (pageIndex < 0)
      {
        return false;
      }
      return CreatePageTexture(static_cast<std::size_t>(pageIndex));
    };
    draw.pushClipScissor = [this](const UiCpu::ClipRect &rect) { ApplyScissor(rect); };
    draw.popClipScissor = [this] {
      if (draw.state.clipDepth <= 0)
      {
        UiCpu::ClipRect full = {0, 0, static_cast<int>(width), static_cast<int>(height)};
        ApplyScissor(full);
        return;
      }
      ApplyScissor(draw.state.clipStack[draw.state.clipDepth - 1]);
    };
  }

  void CRenderer::Impl::Flush()
  {
    if (!draw.state.inFrame || draw.state.batch.empty() || !pipeline)
    {
      return;
    }

    const VkDeviceSize bytes = static_cast<VkDeviceSize>(draw.state.batch.size() * sizeof(Vertex));
    if (vertexCursor + bytes > UiCpu::kMaxVertices * sizeof(Vertex))
    {
      draw.state.batch.clear();
      return;
    }

    std::memcpy(vertexMapped[frameIndex] + vertexCursor, draw.state.batch.data(), static_cast<std::size_t>(bytes));

    const int srv = draw.state.boundSrv < 0 ? 0 : draw.state.boundSrv;
    if (srv >= 0 && srv < kDescriptorSlots)
    {
      vkCmdBindDescriptorSets(commandBuffers[frameIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[static_cast<std::size_t>(srv)], 0, nullptr);
    }

    VkBuffer buffers[] = {vertexBuffers[frameIndex]};
    VkDeviceSize offsets[] = {vertexCursor};
    vkCmdBindVertexBuffers(commandBuffers[frameIndex], 0, 1, buffers, offsets);
    vkCmdDraw(commandBuffers[frameIndex], static_cast<std::uint32_t>(draw.state.batch.size()), 1, 0, 0);

    vertexCursor += static_cast<std::uint32_t>(bytes);
    draw.state.batch.clear();
  }

  void CRenderer::Impl::DestroySurfaceSwap()
  {
    WaitIdle();
    DestroySwapchain();
    if (ownsDevice && surface && instance)
    {
      vkDestroySurfaceKHR(instance, surface, nullptr);
      surface = VK_NULL_HANDLE;
    }
  }

  void CRenderer::Impl::DestroyDeviceOwned()
  {
    if (!ownsDevice || !device)
    {
      return;
    }

    WaitIdle();
    vkDestroyDevice(device, nullptr);
    device = VK_NULL_HANDLE;
    graphicsQueue = VK_NULL_HANDLE;
  }

  void CRenderer::Impl::TeardownGpu()
  {
    WaitIdle();

    DestroyTexture(device, white);
    for (GpuTexture &tex : pageTextures)
    {
      DestroyTexture(device, tex);
    }
    pageTextures.clear();

    if (pipeline)
    {
      vkDestroyPipeline(device, pipeline, nullptr);
      pipeline = VK_NULL_HANDLE;
    }
    if (pipelineLayout)
    {
      vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
      pipelineLayout = VK_NULL_HANDLE;
    }
    if (sampler)
    {
      vkDestroySampler(device, sampler, nullptr);
      sampler = VK_NULL_HANDLE;
    }
    if (descriptorPool)
    {
      vkDestroyDescriptorPool(device, descriptorPool, nullptr);
      descriptorPool = VK_NULL_HANDLE;
    }
    if (descriptorLayout)
    {
      vkDestroyDescriptorSetLayout(device, descriptorLayout, nullptr);
      descriptorLayout = VK_NULL_HANDLE;
    }
  descriptorSets.fill(VK_NULL_HANDLE);

    for (int i = 0; i < kFrames; ++i)
    {
      if (vertexMapped[i] && device)
      {
        vkUnmapMemory(device, vertexMemory[i]);
        vertexMapped[i] = nullptr;
      }
      if (vertexBuffers[i])
      {
        vkDestroyBuffer(device, vertexBuffers[i], nullptr);
        vertexBuffers[i] = VK_NULL_HANDLE;
      }
      if (vertexMemory[i])
      {
        vkFreeMemory(device, vertexMemory[i], nullptr);
        vertexMemory[i] = VK_NULL_HANDLE;
      }
      if (commandPools[i])
      {
        vkDestroyCommandPool(device, commandPools[i], nullptr);
        commandPools[i] = VK_NULL_HANDLE;
      }
      if (fences[i])
      {
        vkDestroyFence(device, fences[i], nullptr);
        fences[i] = VK_NULL_HANDLE;
      }
      if (imageAvailable[i])
      {
        vkDestroySemaphore(device, imageAvailable[i], nullptr);
        imageAvailable[i] = VK_NULL_HANDLE;
      }
      if (renderFinished[i])
      {
        vkDestroySemaphore(device, renderFinished[i], nullptr);
        renderFinished[i] = VK_NULL_HANDLE;
      }
    }

    if (stagingMapped && device)
    {
      vkUnmapMemory(device, stagingMemory);
      stagingMapped = nullptr;
    }
    if (stagingBuffer)
    {
      vkDestroyBuffer(device, stagingBuffer, nullptr);
      stagingBuffer = VK_NULL_HANDLE;
    }
    if (stagingMemory)
    {
      vkFreeMemory(device, stagingMemory, nullptr);
      stagingMemory = VK_NULL_HANDLE;
    }

    if (uploadFence)
    {
      vkDestroyFence(device, uploadFence, nullptr);
      uploadFence = VK_NULL_HANDLE;
    }
    if (uploadPool)
    {
      vkDestroyCommandPool(device, uploadPool, nullptr);
      uploadPool = VK_NULL_HANDLE;
    }
    uploadCommand = VK_NULL_HANDLE;

    if (renderPass)
    {
      vkDestroyRenderPass(device, renderPass, nullptr);
      renderPass = VK_NULL_HANDLE;
    }

    DestroySurfaceSwap();
    DestroyDeviceOwned();

    if (ownsDevice && instance)
    {
      vkDestroyInstance(instance, nullptr);
      instance = VK_NULL_HANDLE;
    }

    attached = false;
    draw.state.inFrame = false;
  }

#if defined(_WIN32)
  bool CRenderer::Impl::InitFromWin32Window(HWND hwnd, int winW, int winH)
  {
    if (!hwnd)
    {
      return false;
    }

    const char *instanceExtensions[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};

    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "FGUI";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "FGUI";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo instanceInfo = {};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &appInfo;
    instanceInfo.enabledExtensionCount = static_cast<std::uint32_t>(std::size(instanceExtensions));
    instanceInfo.ppEnabledExtensionNames = instanceExtensions;

    if (!VkOk(vkCreateInstance(&instanceInfo, nullptr, &instance)))
    {
      return false;
    }
    ownsDevice = true;

    VkWin32SurfaceCreateInfoKHR surfaceInfo = {};
    surfaceInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    surfaceInfo.hinstance = ::GetModuleHandleW(nullptr);
    surfaceInfo.hwnd = hwnd;
    if (!VkOk(vkCreateWin32SurfaceKHR(instance, &surfaceInfo, nullptr, &surface)))
    {
      return false;
    }

    width = static_cast<unsigned int>(std::max(winW, 1));
    height = static_cast<unsigned int>(std::max(winH, 1));
    draw.state.width = width;
    draw.state.height = height;

    if (!PickPhysicalDevice() || !CreateLogicalDevice(nullptr, 0))
    {
      return false;
    }

    if (!CreateSwapchain() || !CreateRenderPass() || !CreateFramebuffers())
    {
      return false;
    }

    if (!CreateDescriptors() || !CreatePipeline() || !CreateWhite())
    {
      return false;
    }

    if (!CreateBuffer(kStagingSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingMemory, &stagingMapped))
    {
      return false;
    }

    VkCommandPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = graphicsFamily;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    if (!VkOk(vkCreateCommandPool(device, &poolInfo, nullptr, &uploadPool)))
    {
      return false;
    }

    VkCommandBufferAllocateInfo cmdAlloc = {};
    cmdAlloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAlloc.commandPool = uploadPool;
    cmdAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAlloc.commandBufferCount = 1;
    if (!VkOk(vkAllocateCommandBuffers(device, &cmdAlloc, &uploadCommand)))
    {
      return false;
    }

    VkFenceCreateInfo fenceInfo = {};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (!VkOk(vkCreateFence(device, &fenceInfo, nullptr, &uploadFence)))
    {
      return false;
    }

    for (int i = 0; i < kFrames; ++i)
    {
      const VkDeviceSize vertexSize = static_cast<VkDeviceSize>(UiCpu::kMaxVertices) * sizeof(Vertex);
      if (!CreateBuffer(vertexSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, vertexBuffers[i], vertexMemory[i], reinterpret_cast<void **>(&vertexMapped[i])))
      {
        return false;
      }

      if (!VkOk(vkCreateCommandPool(device, &poolInfo, nullptr, &commandPools[i])))
      {
        return false;
      }

      cmdAlloc.commandPool = commandPools[i];
      if (!VkOk(vkAllocateCommandBuffers(device, &cmdAlloc, &commandBuffers[i])))
      {
        return false;
      }

      fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
      if (!VkOk(vkCreateFence(device, &fenceInfo, nullptr, &fences[i])))
      {
        return false;
      }
      fenceInfo.flags = 0;

      VkSemaphoreCreateInfo semInfo = {};
      semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
      if (!VkOk(vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailable[i])) || !VkOk(vkCreateSemaphore(device, &semInfo, nullptr, &renderFinished[i])))
      {
        return false;
      }
    }

    frameIndex = 0;
    WireDrawCallbacks();

    INPUT.SetSurface(hwnd);
    return true;
  }
#endif


  bool CRenderer::Impl::InitAttached(const VulkanAttachInfo &info)
  {
    if (!info.device || !info.graphicsQueue || !info.swapchainImages || !info.swapchainImageViews || info.swapchainImageCount == 0)
    {
      return false;
    }

    instance = info.instance;
    physicalDevice = info.physicalDevice;
    device = info.device;
    graphicsQueue = info.graphicsQueue;
    graphicsFamily = info.graphicsQueueFamily;
    swapchain = info.swapchain;
    swapFormat = info.swapchainFormat;
    width = std::max(info.extent.width, 1u);
    height = std::max(info.extent.height, 1u);
    draw.state.width = width;
    draw.state.height = height;
    attached = true;
    ownsDevice = false;
    ownsSwapchain = false;

    swapImages.assign(info.swapchainImages, info.swapchainImages + info.swapchainImageCount);
    swapViews.assign(info.swapchainImageViews, info.swapchainImageViews + info.swapchainImageCount);
    usingExternalSwapViews = true;

    if (!CreateRenderPass() || !CreateFramebuffers())
    {
      return false;
    }

    if (!CreateDescriptors() || !CreatePipeline() || !CreateWhite())
    {
      return false;
    }

    if (!CreateBuffer(kStagingSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingMemory, &stagingMapped))
    {
      return false;
    }

    VkCommandPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = graphicsFamily;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    if (!VkOk(vkCreateCommandPool(device, &poolInfo, nullptr, &uploadPool)))
    {
      return false;
    }

    VkCommandBufferAllocateInfo cmdAlloc = {};
    cmdAlloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAlloc.commandPool = uploadPool;
    cmdAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAlloc.commandBufferCount = 1;
    if (!VkOk(vkAllocateCommandBuffers(device, &cmdAlloc, &uploadCommand)))
    {
      return false;
    }

    VkFenceCreateInfo fenceInfo = {};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (!VkOk(vkCreateFence(device, &fenceInfo, nullptr, &uploadFence)))
    {
      return false;
    }

    for (int i = 0; i < kFrames; ++i)
    {
      const VkDeviceSize vertexSize = static_cast<VkDeviceSize>(UiCpu::kMaxVertices) * sizeof(Vertex);
      if (!CreateBuffer(vertexSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, vertexBuffers[i], vertexMemory[i], reinterpret_cast<void **>(&vertexMapped[i])))
      {
        return false;
      }

      if (!VkOk(vkCreateCommandPool(device, &poolInfo, nullptr, &commandPools[i])))
      {
        return false;
      }

      cmdAlloc.commandPool = commandPools[i];
      if (!VkOk(vkAllocateCommandBuffers(device, &cmdAlloc, &commandBuffers[i])))
      {
        return false;
      }

      fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
      if (!VkOk(vkCreateFence(device, &fenceInfo, nullptr, &fences[i])))
      {
        return false;
      }
      fenceInfo.flags = 0;

      VkSemaphoreCreateInfo semInfo = {};
      semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
      if (!VkOk(vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailable[i])) || !VkOk(vkCreateSemaphore(device, &semInfo, nullptr, &renderFinished[i])))
      {
        return false;
      }
    }

    frameIndex = 0;
    WireDrawCallbacks();
    return true;
  }

  CRenderer::CRenderer() : m_impl(std::make_unique<Impl>())
  {
    m_impl->draw.state.fonts.Initialize();
  }

  CRenderer::~CRenderer()
  {
    Shutdown();
  }

  bool CRenderer::AttachVulkan(const VulkanAttachInfo &info)
  {
    if (!m_impl)
    {
      return false;
    }

    Shutdown();
    m_impl->draw.state.fonts.Initialize();
    const bool ok = m_impl->InitAttached(info);
    if (ok)
    {
      m_impl->attached = true;
    }
    return ok;
  }

  void CRenderer::SetSwapchainImage(std::uint32_t index)
  {
    if (m_impl)
    {
      m_impl->swapImageIndex = index;
    }
  }

  void CRenderer::Shutdown()
  {
    if (!m_impl)
    {
      return;
    }

    m_impl->TeardownGpu();
    UiCpu::DropGpuPages(m_impl->draw.state);
    m_impl->draw.state.fonts.Initialize();
  }

  void CRenderer::Resize(unsigned int newWidth, unsigned int newHeight)
  {
    if (!m_impl || !m_impl->device || newWidth == 0 || newHeight == 0)
    {
      return;
    }

    if (newWidth == m_impl->width && newHeight == m_impl->height)
    {
      return;
    }

    if (m_impl->draw.state.inFrame)
    {
      EndFrame();
    }

    m_impl->WaitIdle();

    if (m_impl->ownsSwapchain && m_impl->surface)
    {
      m_impl->DestroySwapchain();
      m_impl->width = newWidth;
      m_impl->height = newHeight;
      m_impl->draw.state.width = newWidth;
      m_impl->draw.state.height = newHeight;

      if (!m_impl->CreateSwapchain() || !m_impl->CreateRenderPass() || !m_impl->CreateFramebuffers() || !m_impl->CreatePipeline())
      {
        return;
      }
    }
    else
    {
      m_impl->width = newWidth;
      m_impl->height = newHeight;
      m_impl->draw.state.width = newWidth;
      m_impl->draw.state.height = newHeight;
      m_impl->DestroySwapchain();
      if (!m_impl->CreateFramebuffers())
      {
        return;
      }
    }
  }

  bool CRenderer::Initialize(void *window, int width, int height)
  {
    HWND target = static_cast<HWND>(window);
    if (!target || !m_impl)
    {
      return false;
    }

    Shutdown();
    m_impl->draw.state.fonts.Initialize();
    return m_impl->InitFromWin32Window(target, std::max(width, 1), std::max(height, 1));
  }

  void CRenderer::BeginFrame(COLOR clear)
  {
    if (!m_impl || !m_impl->device || m_impl->draw.state.inFrame || m_impl->width == 0 || m_impl->height == 0 || !m_impl->pipeline)
    {
      return;
    }

    const std::uint32_t frame = m_impl->frameIndex;
    m_impl->WaitFrame(frame);
    vkResetFences(m_impl->device, 1, &m_impl->fences[frame]);
    vkResetCommandPool(m_impl->device, m_impl->commandPools[frame], 0);
    vkResetCommandBuffer(m_impl->commandBuffers[frame], 0);

    if (m_impl->ownsSwapchain && m_impl->swapchain)
    {
      const VkResult acquire = vkAcquireNextImageKHR(m_impl->device, m_impl->swapchain, UINT64_MAX, m_impl->imageAvailable[frame], VK_NULL_HANDLE, &m_impl->swapImageIndex);
      if (!VkOk(acquire))
      {
        return;
      }
    }

    if (m_impl->swapImageIndex >= m_impl->swapFramebuffers.size())
    {
      return;
    }

    VkCommandBufferBeginInfo begin = {};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!VkOk(vkBeginCommandBuffer(m_impl->commandBuffers[frame], &begin)))
    {
      return;
    }

    const float clearColor[4] = {clear.m_ucRed / 255.f, clear.m_ucGreen / 255.f, clear.m_ucBlue / 255.f, clear.m_ucAlpha / 255.f};
    VkClearValue clearValue = {};
    clearValue.color.float32[0] = clearColor[0];
    clearValue.color.float32[1] = clearColor[1];
    clearValue.color.float32[2] = clearColor[2];
    clearValue.color.float32[3] = clearColor[3];

    VkRenderPassBeginInfo rpBegin = {};
    rpBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpBegin.renderPass = m_impl->renderPass;
    rpBegin.framebuffer = m_impl->swapFramebuffers[m_impl->swapImageIndex];
    rpBegin.renderArea.extent = {m_impl->width, m_impl->height};
    rpBegin.clearValueCount = 1;
    rpBegin.pClearValues = &clearValue;

    vkCmdBeginRenderPass(m_impl->commandBuffers[frame], &rpBegin, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport = {};
    viewport.width = static_cast<float>(m_impl->width);
    viewport.height = static_cast<float>(m_impl->height);
    viewport.maxDepth = 1.f;
    vkCmdSetViewport(m_impl->commandBuffers[frame], 0, 1, &viewport);

    UiCpu::ClipRect full = {0, 0, static_cast<int>(m_impl->width), static_cast<int>(m_impl->height)};
    m_impl->ApplyScissor(full);

    vkCmdBindPipeline(m_impl->commandBuffers[frame], VK_PIPELINE_BIND_POINT_GRAPHICS, m_impl->pipeline);

    PushConstants pc = {};
    pc.screen[0] = static_cast<float>(m_impl->width);
    pc.screen[1] = static_cast<float>(m_impl->height);
    vkCmdPushConstants(m_impl->commandBuffers[frame], m_impl->pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstants), &pc);

    m_impl->vertexCursor = 0;
    m_impl->draw.state.boundSrv = -1;
    m_impl->draw.state.batch.clear();
    m_impl->draw.state.clipDepth = 0;
    m_impl->draw.state.inFrame = true;
  }

  void CRenderer::EndFrame()
  {
    if (!m_impl || !m_impl->draw.state.inFrame)
    {
      return;
    }

    m_impl->UploadDirty();
    m_impl->Flush();

    const std::uint32_t frame = m_impl->frameIndex;
    vkCmdEndRenderPass(m_impl->commandBuffers[frame]);
    vkEndCommandBuffer(m_impl->commandBuffers[frame]);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit = {};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    if (m_impl->ownsSwapchain)
    {
      submit.waitSemaphoreCount = 1;
      submit.pWaitSemaphores = &m_impl->imageAvailable[frame];
      submit.pWaitDstStageMask = &waitStage;
    }
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &m_impl->commandBuffers[frame];
    if (m_impl->ownsSwapchain)
    {
      submit.signalSemaphoreCount = 1;
      submit.pSignalSemaphores = &m_impl->renderFinished[frame];
    }

    vkQueueSubmit(m_impl->graphicsQueue, 1, &submit, m_impl->fences[frame]);

    if (m_impl->ownsSwapchain && m_impl->swapchain)
    {
      VkPresentInfoKHR present = {};
      present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
      present.waitSemaphoreCount = 1;
      present.pWaitSemaphores = &m_impl->renderFinished[frame];
      present.swapchainCount = 1;
      present.pSwapchains = &m_impl->swapchain;
      present.pImageIndices = &m_impl->swapImageIndex;
      vkQueuePresentKHR(m_impl->graphicsQueue, &present);
    }

    m_impl->frameIndex = (frame + 1) % kFrames;
    m_impl->draw.state.inFrame = false;
  }

  DIMENSION CRenderer::GetScreenSize() const
  {
    if (!m_impl)
    {
      return {0, 0};
    }

    return {static_cast<int>(m_impl->width), static_cast<int>(m_impl->height)};
  }

  UiDraw::Gpu *CRenderer::DrawGpu()
  {
    return m_impl ? &m_impl->draw : nullptr;
  }

} // namespace FGUI

#endif // FGUI_RENDERER_VULKAN