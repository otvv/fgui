//
// FGUI - FreeType font rasterization (shared by GPU backends)
//

#ifndef FGUI_FONT_LIBRARY_HH
#define FGUI_FONT_LIBRARY_HH

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace FGUI
{
  using FONT = std::uint32_t;

  struct FontGlyph
  {
    int page = -1;
    float u0 = 0.f, v0 = 0.f, u1 = 0.f, v1 = 0.f;
    float width = 0.f, height = 0.f;
    float bearingX = 0.f, bearingY = 0.f;
    float advance = 0.f;
  };

  struct FontGlyphBitmap
  {
    int width = 0;
    int height = 0;
    float bearingX = 0.f;
    float bearingY = 0.f;
    float advance = 0.f;
    std::vector<std::uint8_t> alpha;
  };

  struct FontFace
  {
    void *nativeFace = nullptr;
    float size = 0.f;
    float ascent = 0.f;
    float lineHeight = 0.f;
    std::string family;
    int flags = 0;
    bool bold = false;
    std::unordered_map<std::uint32_t, FontGlyph> glyphs;
  };

  class CFontLibrary
  {
  public:
    CFontLibrary();
    ~CFontLibrary();

    CFontLibrary(const CFontLibrary &) = delete;
    CFontLibrary &operator=(const CFontLibrary &) = delete;

    bool Initialize();
    void Shutdown();

    bool CreateFont(FONT &font, const std::string &family, int size, bool bold, int flags);
    bool RasterizeGlyph(FONT font, std::uint32_t codepoint, FontGlyphBitmap &out);
    FontFace *GetFace(FONT font);
    const FontFace *GetFace(FONT font) const;

    static std::uint32_t DecodeUtf8(const std::string &text, std::size_t &index);

  private:
    struct Impl;
    Impl *m_impl = nullptr;
  };

} // namespace FGUI

#endif // FGUI_FONT_LIBRARY_HH