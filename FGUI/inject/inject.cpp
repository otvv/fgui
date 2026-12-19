//
// FGUI - injection (External overlay + Internal composite)
//

#include "inject.hpp"

#include "../config.hpp"
#include "../input/input.hpp"
#include "../renderer/renderer.hpp"

#include <algorithm>
#include <dwmapi.h>

namespace FGUI
{
  namespace Inject
  {
    namespace
    {
      void FeedMouseWheel(std::uintptr_t wheelWparam)
      {
        FGUI::INPUT.AddWheel(GET_WHEEL_DELTA_WPARAM(static_cast<WPARAM>(wheelWparam)));
      }
    } // namespace

    namespace External
    {
      namespace
      {
        HWND g_gameWindow = nullptr;
        HWND g_overlayWindow = nullptr;
        ATOM g_overlayClass = 0;
        unsigned int g_lastWidth = 0;
        unsigned int g_lastHeight = 0;
        bool g_rendererReady = false;

        bool RegisterOverlayClass()
        {
          if (g_overlayClass != 0)
          {
            return true;
          }

          WNDCLASSEXW windowClass = {};
          windowClass.cbSize = sizeof(windowClass);
          windowClass.style = CS_HREDRAW | CS_VREDRAW;
          windowClass.lpfnWndProc = ::DefWindowProcW;
          windowClass.hInstance = ::GetModuleHandleW(nullptr);
          windowClass.lpszClassName = L"FGUI_INJECT_OVERLAY";
          g_overlayClass = ::RegisterClassExW(&windowClass);
          return g_overlayClass != 0;
        }

        struct OverlayLayout
        {
          int originX = 0;
          int originY = 0;
          int width = 0;
          int height = 0;
        };

        OverlayLayout LayoutForGameWindow(HWND gameWindow)
        {
          OverlayLayout layout = {};
          if (!gameWindow)
          {
            return layout;
          }

          if (gameWindow == ::GetDesktopWindow())
          {
            HMONITOR monitor = ::MonitorFromPoint(::POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
            MONITORINFO info = {sizeof(info)};
            if (monitor && ::GetMonitorInfoW(monitor, &info))
            {
              layout.originX = info.rcWork.left;
              layout.originY = info.rcWork.top;
              layout.width = info.rcWork.right - info.rcWork.left;
              layout.height = info.rcWork.bottom - info.rcWork.top;
            }
            return layout;
          }

          RECT client = {};
          ::GetClientRect(gameWindow, &client);
          layout.width = client.right - client.left;
          layout.height = client.bottom - client.top;
          ::POINT origin = {0, 0};
          ::ClientToScreen(gameWindow, &origin);
          layout.originX = origin.x;
          layout.originY = origin.y;
          return layout;
        }

        void ApplyOverlayLayout(const OverlayLayout &layout)
        {
          if (!g_overlayWindow || layout.width <= 0 || layout.height <= 0)
          {
            return;
          }

          ::SetWindowPos(g_overlayWindow, HWND_TOPMOST, layout.originX, layout.originY, layout.width, layout.height, SWP_NOACTIVATE | SWP_SHOWWINDOW);

          const unsigned int uiWidth = static_cast<unsigned int>(layout.width);
          const unsigned int uiHeight = static_cast<unsigned int>(layout.height);
          if (g_rendererReady && (uiWidth != g_lastWidth || uiHeight != g_lastHeight))
          {
            FGUI::RENDER.Resize(uiWidth, uiHeight);
            g_lastWidth = uiWidth;
            g_lastHeight = uiHeight;
          }
        }

        void SyncOverlayWindow()
        {
          if (!g_gameWindow || !g_overlayWindow)
          {
            return;
          }

          if (g_gameWindow != ::GetDesktopWindow() && !::IsWindow(g_gameWindow))
          {
            return;
          }

          ApplyOverlayLayout(LayoutForGameWindow(g_gameWindow));
        }
      } // namespace

      bool Initialize(HWND gameWindow)
      {
        if (!gameWindow || (gameWindow != ::GetDesktopWindow() && !::IsWindow(gameWindow)))
        {
          return false;
        }

        Shutdown();

        g_gameWindow = gameWindow;
        FGUI::INPUT.SetSurface(gameWindow);

        if (!RegisterOverlayClass())
        {
          return false;
        }

#if defined(FGUI_RENDERER_D3D12)
        const DWORD overlayExStyle = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP;
#else
        const DWORD overlayExStyle = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED;
#endif
        g_overlayWindow = ::CreateWindowExW(overlayExStyle, L"FGUI_INJECT_OVERLAY", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, ::GetModuleHandleW(nullptr), nullptr);
        if (!g_overlayWindow)
        {
          g_gameWindow = nullptr;
          return false;
        }

#if defined(FGUI_RENDERER_VULKAN)
        ::SetLayeredWindowAttributes(g_overlayWindow, 0, 255, LWA_ALPHA);
        MARGINS margins = {-1, -1, -1, -1};
        ::DwmExtendFrameIntoClientArea(g_overlayWindow, &margins);
#endif

        const OverlayLayout layout = LayoutForGameWindow(g_gameWindow);
        if (layout.width <= 0 || layout.height <= 0)
        {
          ::DestroyWindow(g_overlayWindow);
          g_overlayWindow = nullptr;
          g_gameWindow = nullptr;
          return false;
        }

        ApplyOverlayLayout(layout);

#if defined(FGUI_RENDERER_D3D12)
        if (!FGUI::RENDER.Initialize(g_overlayWindow))
        {
          ::DestroyWindow(g_overlayWindow);
          g_overlayWindow = nullptr;
          g_gameWindow = nullptr;
          return false;
        }

#elif defined(FGUI_RENDERER_VULKAN)
        if (!FGUI::RENDER.Initialize(g_overlayWindow, layout.width, layout.height))
        {
          ::DestroyWindow(g_overlayWindow);
          g_overlayWindow = nullptr;
          g_gameWindow = nullptr;
          return false;
        }
#endif

        FGUI::INPUT.SetSurface(g_overlayWindow);
        g_rendererReady = true;
        g_lastWidth = static_cast<unsigned int>(layout.width);
        g_lastHeight = static_cast<unsigned int>(layout.height);
        return true;
      }

      void OnMouseWheel(std::uintptr_t wheelWparam)
      {
        FeedMouseWheel(wheelWparam);
      }

      void Frame(const std::function<void()> &drawUi)
      {
        if (!g_rendererReady)
        {
          return;
        }

        SyncOverlayWindow();
        FGUI::RENDER.BeginFrame(FGUI::COLOR(0, 0, 0, 0));
        if (drawUi)
        {
          drawUi();
        }
        FGUI::RENDER.EndFrame();
      }

      void Shutdown()
      {
        FGUI::RENDER.Shutdown();

        if (g_overlayWindow && ::IsWindow(g_overlayWindow))
        {
          ::DestroyWindow(g_overlayWindow);
        }

        g_overlayWindow = nullptr;
        g_gameWindow = nullptr;
        g_rendererReady = false;
        g_lastWidth = 0;
        g_lastHeight = 0;
      }

      HWND OverlayWindow()
      {
        return g_overlayWindow;
      }
    } // namespace External

    namespace Internal
    {
      namespace
      {
        bool g_inputReady = false;
        bool g_swapchainReady = false;
      } // namespace

      bool Initialize(HWND gameWindow)
      {
        if (!gameWindow || !::IsWindow(gameWindow))
        {
          return false;
        }

        Shutdown();
        FGUI::INPUT.SetSurface(gameWindow);
        g_inputReady = true;
        return true;
      }

#if defined(FGUI_RENDERER_VULKAN)
      bool OnSwapchain(const SwapchainInfo &info)
      {
        if (!g_inputReady)
        {
          return false;
        }

        CRenderer::VulkanAttachInfo attach = {};
        attach.instance = info.instance;
        attach.physicalDevice = info.physicalDevice;
        attach.device = info.device;
        attach.graphicsQueue = info.graphicsQueue;
        attach.graphicsQueueFamily = info.graphicsQueueFamily;
        attach.swapchainFormat = info.format;
        attach.swapchain = info.swapchain;
        attach.swapchainImageCount = info.imageCount;
        attach.swapchainImages = info.images;
        attach.swapchainImageViews = info.imageViews;
        attach.extent = {std::max(info.width, 1u), std::max(info.height, 1u)};

        FGUI::RENDER.Shutdown();
        const bool ok = FGUI::RENDER.AttachVulkan(attach);
        g_swapchainReady = ok;
        return ok;
      }
#endif

#if defined(FGUI_RENDERER_D3D12)
      bool OnSwapchain(const D3D12SwapchainInfo &info)
      {
        if (!g_inputReady || !info.device || !info.queue || !info.swapchain)
        {
          return false;
        }

        CRenderer::D3D12AttachInfo attach = {};
        attach.device = info.device;
        attach.queue = info.queue;
        attach.swapchain = info.swapchain;
        attach.width = std::max(info.width, 1u);
        attach.height = std::max(info.height, 1u);

        FGUI::RENDER.Shutdown();
        const bool ok = FGUI::RENDER.AttachD3D12(attach);
        g_swapchainReady = ok;
        return ok;
      }
#endif

      void Frame(std::uint32_t swapchainImageIndex, const std::function<void()> &drawUi)
      {
        if (!g_swapchainReady)
        {
          return;
        }

#if defined(FGUI_RENDERER_D3D12)
        FGUI::RENDER.SetBackBufferIndex(swapchainImageIndex);
#elif defined(FGUI_RENDERER_VULKAN)
        FGUI::RENDER.SetSwapchainImage(swapchainImageIndex);
#endif
        FGUI::RENDER.BeginFrame(FGUI::CONFIG.m_clrBackground);
        if (drawUi)
        {
          drawUi();
        }
        FGUI::RENDER.EndFrame();
      }

      void OnMouseWheel(std::uintptr_t wheelWparam)
      {
        FeedMouseWheel(wheelWparam);
      }

      void Shutdown()
      {
        FGUI::RENDER.Shutdown();
        g_inputReady = false;
        g_swapchainReady = false;
      }

    } // namespace Internal

  } // namespace Inject
} // namespace FGUI