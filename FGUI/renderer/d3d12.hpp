//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_D3D12_HH
#define FGUI_D3D12_HH

#include <cstdint>
#include <memory>
#include <string>

#include "../internal/definitions.hpp"

#ifdef _WIN32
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

namespace FGUI
{
  // Opaque handle. Zero means "no font".
  using FONT = std::uint32_t;

  // Direct3D 12 renderer. Draws the same primitives the widgets already use:
  // rectangles, outlines, gradients, lines and text. One batched draw per
  // texture, so color pickers and cursor sprites stay cheap.
  class CRenderer
  {
  public:
    CRenderer();
    ~CRenderer();

    CRenderer(const CRenderer &) = delete;
    CRenderer &operator=(const CRenderer &) = delete;

    // Bind to a window the caller already created.
    bool Initialize(HWND window);

    // Create a window and a swap chain for it.
    bool Initialize(int width, int height, const wchar_t *title);

    void Shutdown();

    void Resize(unsigned int width, unsigned int height);

    // Dispatch Win32 messages. Returns false once the window is closed.
    bool PumpMessages();

    void BeginFrame(COLOR clear = COLOR(12, 9, 20, 255));
    void EndFrame();

    // Pixel clip. Push intersects with the clip already in effect. Pop restores it.
    void PushClip(int x, int y, int width, int height);
    void PopClip();

    HWND Window() const;

    // Window that BlurredRectangle samples. Empty uses the window under FGUI.
    void SetBackdrop(HWND window);

    void CreateFont(FONT &font, const std::string &family, int size, int flags, bool bold);
    FONT BoldFont(FONT font);
    DIMENSION GetScreenSize() const;
    DIMENSION GetTextSize(FONT font, const std::string &text);
    void Rectangle(int x, int y, int width, int height, COLOR color);
    void Outline(int x, int y, int width, int height, COLOR color);
    void Gradient(int x, int y, int width, int height, COLOR first, COLOR second, bool horizontal);
    // Rounded panels and buttons. Glass is the static top-lit shade.
    // corners: 0 all, 1 top only, 2 bottom only. Middle rows pass a radius of 0.
    void RoundedRectangle(int x, int y, int width, int height, int radius, COLOR color, bool glass = false, int corners = 0);
    // Frosted fill. Samples what has already been drawn and blurs it under a tint.
    void RoundedBlurredRectangle(int x, int y, int width, int height, int radius, COLOR tint);
    void BlurredRectangle(int x, int y, int width, int height, COLOR tint);
    void RoundedGradient(int x, int y, int width, int height, int radius, COLOR first, COLOR second, bool horizontal, bool glass = false, int corners = 0);
    void Line(int x1, int y1, int x2, int y2, COLOR color);
    void Text(int x, int y, FONT font, COLOR color, const std::string &text);

  private:
    static LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    struct Impl;
    std::unique_ptr<Impl> m_impl;
  };

  inline CRenderer RENDER;

} // namespace FGUI

#endif // FGUI_D3D12_HH
