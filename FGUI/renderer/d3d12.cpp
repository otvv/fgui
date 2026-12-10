//
// FGUI - feature rich graphical user interface
//

#include "d3d12.hpp"
#include "../input/input.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <dwrite.h>
#include <unordered_map>
#include <vector>
#include <wrl/client.h>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "gdi32.lib")

using Microsoft::WRL::ComPtr;

namespace FGUI
{
  namespace
  {
    constexpr int kFrames = 2;
    constexpr int kAtlas = 2048;
    constexpr UINT kMaxVertices = 200000;
    constexpr int kMaxPages = 8;
    constexpr int kSceneSrv = kMaxPages + 1;
    constexpr int kImageSrv = kMaxPages + 2;

    const char *kShader = R"(
cbuffer Screen : register(b0)
{
    float2 g_screen;
    float g_time;
    float g_pad;
};

Texture2D g_texture : register(t0);
SamplerState g_sampler : register(s0);

struct VSIn
{
    float2 pos : POSITION;
    float2 uv : TEXCOORD0;
    float2 local : TEXCOORD1;
    float2 size : TEXCOORD2;
    float2 effect : TEXCOORD3;
    float4 color : COLOR;
};

struct VSOut
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float2 local : TEXCOORD1;
    float2 size : TEXCOORD2;
    float2 effect : TEXCOORD3;
    float4 color : COLOR;
};

VSOut VSMain(VSIn input)
{
    VSOut output;
    float2 ndc;
    ndc.x = (input.pos.x / g_screen.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (input.pos.y / g_screen.y) * 2.0;
    output.pos = float4(ndc, 0.0, 1.0);
    output.uv = input.uv;
    output.local = input.local;
    output.size = input.size;
    output.effect = input.effect;
    output.color = input.color;
    return output;
}

float4 PSMain(VSOut input) : SV_TARGET
{
    float packed = input.effect.y;
    if (packed > 4.5 && packed < 5.5)
    {
        float4 texel = g_texture.Sample(g_sampler, input.uv);
        return float4(texel.rgb, texel.a * input.color.a);
    }
    float corners = floor(packed / 10.0 + 0.5);
    float mode = packed - corners * 10.0;

    float clipMask = 1.0;
    float radius = input.effect.x;
    if (radius > 0.5 && input.size.x > 1.0 && input.size.y > 1.0)
    {
        float2 halfSize = input.size * 0.5;
        float2 p = (input.local - 0.5) * input.size;
        float r = min(radius, min(halfSize.x, halfSize.y));
        // 0 all, 1 top, 2 bottom, 4 top-left, 5 bottom-left, 6 left side.
        if (corners > 0.5 && corners < 1.5 && p.y > 0.0)
        {
            r = 0.0;
        }
        else if (corners > 1.5 && corners < 2.5 && p.y < 0.0)
        {
            r = 0.0;
        }
        else if (corners > 3.5 && corners < 4.5 && (p.y > 0.0 || p.x > 0.0))
        {
            r = 0.0;
        }
        else if (corners > 4.5 && corners < 5.5 && (p.y < 0.0 || p.x > 0.0))
        {
            r = 0.0;
        }
        else if (corners > 5.5 && corners < 6.5 && p.x > 0.0)
        {
            r = 0.0;
        }
        else if (corners > 6.5 && corners < 7.5 && p.x < 0.0)
        {
            r = 0.0;
        }
        else if (corners > 7.5 && corners < 8.5 && (p.y < 0.0 || p.x < 0.0))
        {
            r = 0.0;
        }
        float2 q = abs(p) - (halfSize - r);
        float dist = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
        clipMask = saturate(0.8 - dist);
    }
    if (mode > 3.5)
    {
        float2 texel = float2(1.0, 1.0) / max(g_screen, float2(1.0, 1.0));
        float2 uv = input.pos.xy * texel;
        float3 sum = 0.0;
        float weight = 0.0;
        [unroll]
        for (int sampleY = -3; sampleY <= 3; ++sampleY)
        {
            [unroll]
            for (int sampleX = -3; sampleX <= 3; ++sampleX)
            {
                float w = exp(-(sampleX * sampleX + sampleY * sampleY) * 0.22);
                sum += g_texture.SampleLevel(g_sampler, uv + float2(sampleX, sampleY) * texel * 2.5, 0).rgb * w;
                weight += w;
            }
        }

        float3 rgb = sum / max(weight, 0.001);
        rgb = lerp(rgb, input.color.rgb, input.color.a);
        float lip = smoothstep(0.22, 0.0, input.local.y);
        rgb += lip * 0.06;
        return float4(rgb, clipMask);
    }

    float coverage = g_texture.Sample(g_sampler, input.uv).a;
    float alpha = input.color.a * coverage * clipMask;

    float3 rgb = input.color.rgb;
    bool glass = mode > 1.5;

    if (glass)
    {
        float y = input.local.y;
        float lip = smoothstep(0.18, 0.0, y);
        float wash = pow(saturate(1.0 - y * 1.25), 1.8);
        float belly = smoothstep(0.48, 1.0, y);
        rgb = lerp(rgb * 1.18, rgb * 0.72, saturate(y));
        rgb += lip * 0.34 + wash * 0.12;
        rgb *= lerp(1.0, 0.82, belly);
    }

    return float4(rgb, alpha);
}
)";

    struct Vertex
    {
      float x, y;
      float u, v;
      float lx, ly;
      float sx, sy;
      float radius;
      float shimmer;
      std::uint32_t color;
    };

    std::uint32_t PackColor(COLOR color)
    {
      return std::uint32_t(color.m_ucRed) | (std::uint32_t(color.m_ucGreen) << 8) | (std::uint32_t(color.m_ucBlue) << 16) | (std::uint32_t(color.m_ucAlpha) << 24);
    }

    std::wstring Widen(const std::string &text)
    {
      if (text.empty())
      {
        return {};
      }

      const int length = ::MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
      if (length <= 1)
      {
        return {};
      }

      std::wstring wide(static_cast<std::size_t>(length - 1), L'\0');
      ::MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), length);
      return wide;
    }

    std::uint32_t DecodeUtf8(const std::string &text, std::size_t &index)
    {
      const auto lead = static_cast<unsigned char>(text[index++]);
      if (lead < 0x80)
      {
        return lead;
      }

      int extra = 0;
      std::uint32_t codepoint = 0;
      if ((lead & 0xE0) == 0xC0)
      {
        extra = 1;
        codepoint = lead & 0x1F;
      }
      else if ((lead & 0xF0) == 0xE0)
      {
        extra = 2;
        codepoint = lead & 0x0F;
      }
      else if ((lead & 0xF8) == 0xF0)
      {
        extra = 3;
        codepoint = lead & 0x07;
      }
      else
      {
        return '?';
      }

      for (int i = 0; i < extra; ++i)
      {
        if (index >= text.size())
        {
          return '?';
        }

        const auto next = static_cast<unsigned char>(text[index++]);
        if ((next & 0xC0) != 0x80)
        {
          return '?';
        }

        codepoint = (codepoint << 6) | (next & 0x3F);
      }

      return codepoint;
    }
  } // namespace

  struct Glyph
  {
    int page = -1;
    float u0 = 0.f, v0 = 0.f, u1 = 0.f, v1 = 0.f;
    float width = 0.f, height = 0.f;
    float bearingX = 0.f, bearingY = 0.f;
    float advance = 0.f;
  };

  struct FontData
  {
    ComPtr<IDWriteFontFace> face;
    float size = 0.f;
    float ascent = 0.f;
    float lineHeight = 0.f;
    std::uint32_t designUnits = 1;
    std::string family;
    int flags = 0;
    bool bold = false;
    std::unordered_map<std::uint32_t, Glyph> glyphs;
  };

  struct AtlasPage
  {
    ComPtr<ID3D12Resource> texture;
    std::vector<std::uint8_t> pixels;
    int penX = 1;
    int penY = 1;
    int rowHeight = 0;
    int srv = 0;
    bool dirty = false;
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COPY_DEST;
  };

  struct CRenderer::Impl
  {
    HWND window = nullptr;
    HWND backdropSource = nullptr;
    bool ownsWindow = false;
    bool inFrame = false;
    UINT width = 0;
    UINT height = 0;
    UINT frameIndex = 0;
    UINT rtvSize = 0;
    UINT srvSize = 0;
    UINT64 fenceValue = 0;
    UINT64 fenceValues[kFrames] = {};
    UINT vertexCursor = 0;
    int boundSrv = -1;
    float time = 0.f;
    LARGE_INTEGER clockFreq{};
    LARGE_INTEGER clockStart{};

    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swap;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
    ComPtr<ID3D12Resource> targets[kFrames];
    D3D12_RESOURCE_STATES targetState[kFrames] = {D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_PRESENT};
    ComPtr<ID3D12CommandAllocator> allocators[kFrames];
    ComPtr<ID3D12GraphicsCommandList> commands;
    ComPtr<ID3D12CommandAllocator> uploadAllocator;
    ComPtr<ID3D12GraphicsCommandList> uploadCommands;
    ComPtr<ID3D12RootSignature> root;
    ComPtr<ID3D12PipelineState> pipeline;
    ComPtr<ID3D12Resource> vertices[kFrames];
    std::uint8_t *mapped[kFrames] = {};
    ComPtr<ID3D12Resource> textureUpload;
    ComPtr<ID3D12Fence> fence;
    HANDLE fenceEvent = nullptr;
    ComPtr<ID3D12Resource> white;
    ComPtr<ID3D12Resource> image;
    D3D12_RESOURCE_STATES imageState = D3D12_RESOURCE_STATE_COPY_DEST;
    int imageWidth = 0;
    int imageHeight = 0;
    ULONGLONG backdropTick = 0;
    ComPtr<ID3D12Resource> scene;
    D3D12_RESOURCE_STATES sceneState = D3D12_RESOURCE_STATE_COPY_DEST;

    ComPtr<IDWriteFactory> dwrite;
    std::vector<FontData> fonts;
    std::vector<AtlasPage> pages;
    std::vector<Vertex> batch;
    D3D12_RECT clipStack[8] = {};
    int clipDepth = 0;

    bool EnsureFactory();
    bool CreateDevice(HWND target);
    bool CreatePipeline();
    bool CreateWhite();
    bool SetImage(const std::uint8_t *rgba, int imageWidth, int imageHeight);
    void SampleBackdrop();
    bool CreatePageTexture(AtlasPage &page);
    bool EnsureScene();
    void CaptureScene();
    void Transition(ID3D12GraphicsCommandList *list, ID3D12Resource *resource, D3D12_RESOURCE_STATES &state, D3D12_RESOURCE_STATES next);
    void CopyTexture(ID3D12GraphicsCommandList *list, ID3D12Resource *destination, const std::uint8_t *pixels, UINT64 uploadOffset);
    void UploadDirty();
    void Flush();
    void UseSrv(int srv);
    void PushClip(int x, int y, int width, int height);
    void PopClip();
    void Quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, std::uint32_t color, float radius = 0.f, float shimmer = 0.f);
    void ColoredQuad(float x, float y, float w, float h, std::uint32_t topLeft, std::uint32_t topRight, std::uint32_t bottomRight, std::uint32_t bottomLeft, float radius = 0.f, float shimmer = 0.f);
    bool Pack(int width, int height, int &outX, int &outY, int &pageIndex);
    Glyph &EnsureGlyph(FontData &font, std::uint32_t codepoint);
    void Wait(UINT64 value);
    void WaitForGpu();
    void ReleaseTargets();
  };

  bool CRenderer::Impl::EnsureFactory()
  {
    if (dwrite)
    {
      return true;
    }

    return SUCCEEDED(::DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown **>(dwrite.GetAddressOf())));
  }

  void CRenderer::Impl::Wait(UINT64 value)
  {
    if (fence && fence->GetCompletedValue() < value)
    {
      fence->SetEventOnCompletion(value, fenceEvent);
      ::WaitForSingleObject(fenceEvent, INFINITE);
    }
  }

  void CRenderer::Impl::WaitForGpu()
  {
    if (!queue || !fence)
    {
      return;
    }

    const UINT64 value = ++fenceValue;
    queue->Signal(fence.Get(), value);
    Wait(value);
  }

  void CRenderer::Impl::Transition(ID3D12GraphicsCommandList *list, ID3D12Resource *resource, D3D12_RESOURCE_STATES &state, D3D12_RESOURCE_STATES next)
  {
    if (!resource || state == next)
    {
      return;
    }

    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource;
    barrier.Transition.StateBefore = state;
    barrier.Transition.StateAfter = next;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    list->ResourceBarrier(1, &barrier);
    state = next;
  }

  void CRenderer::Impl::CopyTexture(ID3D12GraphicsCommandList *list, ID3D12Resource *destination, const std::uint8_t *pixels, UINT64 uploadOffset)
  {
    D3D12_RESOURCE_DESC description = destination->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
    UINT rows = 0;
    UINT64 rowSize = 0;
    UINT64 total = 0;
    device->GetCopyableFootprints(&description, 0, 1, uploadOffset, &footprint, &rows, &rowSize, &total);

    std::uint8_t *destinationBytes = nullptr;
    textureUpload->Map(0, nullptr, reinterpret_cast<void **>(&destinationBytes));
    const UINT pitch = static_cast<UINT>(description.Width) * 4;
    for (UINT row = 0; row < description.Height; ++row)
    {
      std::memcpy(destinationBytes + footprint.Offset + row * footprint.Footprint.RowPitch, pixels + row * pitch, pitch);
    }
    textureUpload->Unmap(0, nullptr);

    D3D12_TEXTURE_COPY_LOCATION source = {};
    source.pResource = textureUpload.Get();
    source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    source.PlacedFootprint = footprint;

    D3D12_TEXTURE_COPY_LOCATION dest = {};
    dest.pResource = destination;
    dest.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;

    list->CopyTextureRegion(&dest, 0, 0, 0, &source, nullptr);
  }

  void CRenderer::Impl::UploadDirty()
  {
    bool dirty = false;
    for (const AtlasPage &page : pages)
    {
      dirty = dirty || (page.dirty && page.texture);
    }

    if (!dirty || !textureUpload)
    {
      return;
    }

    // The upload heap is shared across frames, so earlier copies must be finished
    // before it is written again. The open frame list has not been submitted yet.
    WaitForGpu();

    auto record = [&](ID3D12GraphicsCommandList *list) {
      UINT64 offset = 0;
      for (AtlasPage &page : pages)
      {
        if (!page.dirty || !page.texture)
        {
          continue;
        }

        Transition(list, page.texture.Get(), page.state, D3D12_RESOURCE_STATE_COPY_DEST);
        CopyTexture(list, page.texture.Get(), page.pixels.data(), offset);
        Transition(list, page.texture.Get(), page.state, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        page.dirty = false;

        D3D12_RESOURCE_DESC description = page.texture->GetDesc();
        UINT rows = 0;
        UINT64 rowSize = 0;
        UINT64 total = 0;
        device->GetCopyableFootprints(&description, 0, 1, offset, nullptr, &rows, &rowSize, &total);
        offset = (offset + total + 511ull) & ~511ull;
      }
    };

    if (inFrame)
    {
      Flush();
      record(commands.Get());
      return;
    }

    uploadAllocator->Reset();
    uploadCommands->Reset(uploadAllocator.Get(), nullptr);
    record(uploadCommands.Get());
    uploadCommands->Close();
    ID3D12CommandList *lists[] = {uploadCommands.Get()};
    queue->ExecuteCommandLists(1, lists);
    WaitForGpu();
  }

  void CRenderer::Impl::Flush()
  {
    if (!inFrame || batch.empty())
    {
      return;
    }

    const UINT bytes = static_cast<UINT>(batch.size() * sizeof(Vertex));
    if (vertexCursor + bytes > kMaxVertices * sizeof(Vertex))
    {
      batch.clear();
      return;
    }

    std::memcpy(mapped[frameIndex] + vertexCursor, batch.data(), bytes);

    D3D12_VERTEX_BUFFER_VIEW view = {};
    view.BufferLocation = vertices[frameIndex]->GetGPUVirtualAddress() + vertexCursor;
    view.SizeInBytes = bytes;
    view.StrideInBytes = sizeof(Vertex);
    commands->IASetVertexBuffers(0, 1, &view);

    const int srv = boundSrv < 0 ? 0 : boundSrv;
    D3D12_GPU_DESCRIPTOR_HANDLE gpu = srvHeap->GetGPUDescriptorHandleForHeapStart();
    gpu.ptr += static_cast<UINT64>(srv) * srvSize;
    commands->SetGraphicsRootDescriptorTable(1, gpu);
    commands->DrawInstanced(static_cast<UINT>(batch.size()), 1, 0, 0);

    vertexCursor += bytes;
    batch.clear();
  }

  void CRenderer::Impl::PushClip(int x, int y, int clipWidth, int clipHeight)
  {
    if (!inFrame || clipDepth >= 8)
    {
      return;
    }

    Flush();

    D3D12_RECT next = {x, y, x + clipWidth, y + clipHeight};

    if (clipDepth > 0)
    {
      const D3D12_RECT &previous = clipStack[clipDepth - 1];
      next.left = std::max(next.left, previous.left);
      next.top = std::max(next.top, previous.top);
      next.right = std::min(next.right, previous.right);
      next.bottom = std::min(next.bottom, previous.bottom);
    }

    next.left = std::max<LONG>(0, std::min(next.left, static_cast<LONG>(width)));
    next.top = std::max<LONG>(0, std::min(next.top, static_cast<LONG>(height)));
    next.right = std::max(next.left, std::min(next.right, static_cast<LONG>(width)));
    next.bottom = std::max(next.top, std::min(next.bottom, static_cast<LONG>(height)));

    clipStack[clipDepth++] = next;
    commands->RSSetScissorRects(1, &next);
  }

  void CRenderer::Impl::PopClip()
  {
    if (!inFrame || clipDepth <= 0)
    {
      return;
    }

    Flush();
    --clipDepth;

    if (clipDepth == 0)
    {
      D3D12_RECT scissor = {0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
      commands->RSSetScissorRects(1, &scissor);
      return;
    }

    commands->RSSetScissorRects(1, &clipStack[clipDepth - 1]);
  }

  void CRenderer::Impl::UseSrv(int srv)
  {
    if (srv == boundSrv)
    {
      return;
    }

    Flush();
    boundSrv = srv;
  }

  void CRenderer::Impl::Quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, std::uint32_t color, float radius, float shimmer)
  {
    if (batch.size() + 6 > kMaxVertices)
    {
      Flush();
    }

    const bool effect = radius > 0.f || shimmer > 0.f;
    const float sx = effect ? w : 0.f;
    const float sy = effect ? h : 0.f;
    const float lx1 = effect ? 1.f : 0.f;
    const float ly1 = effect ? 1.f : 0.f;

    const Vertex corners[4] = {
        {x, y, u0, v0, 0.f, 0.f, sx, sy, radius, shimmer, color},
        {x + w, y, u1, v0, lx1, 0.f, sx, sy, radius, shimmer, color},
        {x + w, y + h, u1, v1, lx1, ly1, sx, sy, radius, shimmer, color},
        {x, y + h, u0, v1, 0.f, ly1, sx, sy, radius, shimmer, color},
    };

    batch.push_back(corners[0]);
    batch.push_back(corners[1]);
    batch.push_back(corners[2]);
    batch.push_back(corners[0]);
    batch.push_back(corners[2]);
    batch.push_back(corners[3]);
  }

  void CRenderer::Impl::ColoredQuad(float x, float y, float w, float h, std::uint32_t topLeft, std::uint32_t topRight, std::uint32_t bottomRight, std::uint32_t bottomLeft, float radius, float shimmer)
  {
    if (batch.size() + 6 > kMaxVertices)
    {
      Flush();
    }

    const bool effect = radius > 0.f || shimmer > 0.f;
    const float sx = effect ? w : 0.f;
    const float sy = effect ? h : 0.f;

    const Vertex corners[4] = {
        {x, y, 0.f, 0.f, 0.f, 0.f, sx, sy, radius, shimmer, topLeft},
        {x + w, y, 1.f, 0.f, effect ? 1.f : 0.f, 0.f, sx, sy, radius, shimmer, topRight},
        {x + w, y + h, 1.f, 1.f, effect ? 1.f : 0.f, effect ? 1.f : 0.f, sx, sy, radius, shimmer, bottomRight},
        {x, y + h, 0.f, 1.f, 0.f, effect ? 1.f : 0.f, sx, sy, radius, shimmer, bottomLeft},
    };

    batch.push_back(corners[0]);
    batch.push_back(corners[1]);
    batch.push_back(corners[2]);
    batch.push_back(corners[0]);
    batch.push_back(corners[2]);
    batch.push_back(corners[3]);
  }

  bool CRenderer::Impl::CreatePageTexture(AtlasPage &page)
  {
    if (!device || page.texture)
    {
      return page.texture != nullptr;
    }

    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC description = {};
    description.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    description.Width = kAtlas;
    description.Height = kAtlas;
    description.DepthOrArraySize = 1;
    description.MipLevels = 1;
    description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &description, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&page.texture))))
    {
      return false;
    }

    page.state = D3D12_RESOURCE_STATE_COPY_DEST;
    page.dirty = true;

    D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
    view.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    view.Texture2D.MipLevels = 1;

    D3D12_CPU_DESCRIPTOR_HANDLE cpu = srvHeap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += static_cast<UINT64>(page.srv) * srvSize;
    device->CreateShaderResourceView(page.texture.Get(), &view, cpu);
    return true;
  }

  bool CRenderer::Impl::Pack(int glyphWidth, int glyphHeight, int &outX, int &outY, int &pageIndex)
  {
    glyphWidth = std::max(glyphWidth, 1);
    glyphHeight = std::max(glyphHeight, 1);

    for (int attempt = 0; attempt < 2; ++attempt)
    {
      if (pages.empty())
      {
        AtlasPage page;
        page.pixels.assign(static_cast<std::size_t>(kAtlas) * kAtlas * 4, 0);
        page.srv = 1;
        pages.push_back(std::move(page));
        if (device)
        {
          CreatePageTexture(pages.back());
        }
      }

      AtlasPage &page = pages.back();
      if (page.penX + glyphWidth + 1 >= kAtlas)
      {
        page.penX = 1;
        page.penY += page.rowHeight + 1;
        page.rowHeight = 0;
      }

      if (page.penY + glyphHeight + 1 < kAtlas)
      {
        outX = page.penX;
        outY = page.penY;
        page.penX += glyphWidth + 1;
        page.rowHeight = std::max(page.rowHeight, glyphHeight);
        pageIndex = static_cast<int>(pages.size()) - 1;
        page.dirty = true;
        return true;
      }

      if (static_cast<int>(pages.size()) >= kMaxPages)
      {
        return false;
      }

      AtlasPage next;
      next.pixels.assign(static_cast<std::size_t>(kAtlas) * kAtlas * 4, 0);
      next.srv = static_cast<int>(pages.size()) + 1;
      pages.push_back(std::move(next));
      if (device)
      {
        CreatePageTexture(pages.back());
      }
    }

    return false;
  }

  Glyph &CRenderer::Impl::EnsureGlyph(FontData &font, std::uint32_t codepoint)
  {
    const auto found = font.glyphs.find(codepoint);
    if (found != font.glyphs.end())
    {
      return found->second;
    }

    Glyph glyph;
    if (!font.face)
    {
      return font.glyphs.emplace(codepoint, glyph).first->second;
    }

    UINT16 index = 0;
    font.face->GetGlyphIndices(&codepoint, 1, &index);

    DWRITE_GLYPH_METRICS metrics = {};
    font.face->GetDesignGlyphMetrics(&index, 1, &metrics, FALSE);
    const float scale = font.size / static_cast<float>(font.designUnits);
    glyph.advance = metrics.advanceWidth * scale;

    DWRITE_GLYPH_RUN run = {};
    run.fontFace = font.face.Get();
    run.fontEmSize = font.size;
    run.glyphCount = 1;
    run.glyphIndices = &index;

    ComPtr<IDWriteGlyphRunAnalysis> analysis;
    if (FAILED(dwrite->CreateGlyphRunAnalysis(&run, 1.f, nullptr, DWRITE_RENDERING_MODE_NATURAL, DWRITE_MEASURING_MODE_NATURAL, 0.f, 0.f, &analysis)))
    {
      return font.glyphs.emplace(codepoint, glyph).first->second;
    }

    RECT bounds = {};
    analysis->GetAlphaTextureBounds(DWRITE_TEXTURE_CLEARTYPE_3x1, &bounds);
    const int glyphWidth = bounds.right - bounds.left;
    const int glyphHeight = bounds.bottom - bounds.top;

    if (glyphWidth > 0 && glyphHeight > 0)
    {
      std::vector<BYTE> alpha(static_cast<std::size_t>(glyphWidth) * glyphHeight * 3);
      if (SUCCEEDED(analysis->CreateAlphaTexture(DWRITE_TEXTURE_CLEARTYPE_3x1, &bounds, alpha.data(), static_cast<UINT32>(alpha.size()))))
      {
        int packedX = 0;
        int packedY = 0;
        int pageIndex = 0;
        if (Pack(glyphWidth, glyphHeight, packedX, packedY, pageIndex))
        {
          AtlasPage &page = pages[pageIndex];
          for (int row = 0; row < glyphHeight; ++row)
          {
            for (int column = 0; column < glyphWidth; ++column)
            {
              const std::size_t source = (static_cast<std::size_t>(row) * glyphWidth + column) * 3;
              const std::uint8_t coverage = static_cast<std::uint8_t>((alpha[source] + alpha[source + 1] + alpha[source + 2]) / 3);
              const std::size_t dest = ((static_cast<std::size_t>(packedY + row) * kAtlas) + (packedX + column)) * 4;
              page.pixels[dest + 0] = 255;
              page.pixels[dest + 1] = 255;
              page.pixels[dest + 2] = 255;
              page.pixels[dest + 3] = coverage;
            }
          }

          glyph.page = pageIndex;
          glyph.width = static_cast<float>(glyphWidth);
          glyph.height = static_cast<float>(glyphHeight);
          glyph.bearingX = static_cast<float>(bounds.left);
          glyph.bearingY = static_cast<float>(bounds.top);
          glyph.u0 = packedX / static_cast<float>(kAtlas);
          glyph.v0 = packedY / static_cast<float>(kAtlas);
          glyph.u1 = (packedX + glyphWidth) / static_cast<float>(kAtlas);
          glyph.v1 = (packedY + glyphHeight) / static_cast<float>(kAtlas);
        }
      }
    }

    return font.glyphs.emplace(codepoint, glyph).first->second;
  }

  bool CRenderer::Impl::CreatePipeline()
  {
    ComPtr<ID3DBlob> vertexShader;
    ComPtr<ID3DBlob> pixelShader;
    ComPtr<ID3DBlob> errors;

    if (FAILED(::D3DCompile(kShader, std::strlen(kShader), nullptr, nullptr, nullptr, "VSMain", "vs_5_0", 0, 0, &vertexShader, &errors)))
    {
      if (errors)
      {
        ::OutputDebugStringA(static_cast<const char *>(errors->GetBufferPointer()));
      }
      return false;
    }

    if (FAILED(::D3DCompile(kShader, std::strlen(kShader), nullptr, nullptr, nullptr, "PSMain", "ps_5_0", 0, 0, &pixelShader, &errors)))
    {
      if (errors)
      {
        ::OutputDebugStringA(static_cast<const char *>(errors->GetBufferPointer()));
      }
      return false;
    }

    D3D12_DESCRIPTOR_RANGE range = {};
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors = 1;
    range.BaseShaderRegister = 0;
    range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER parameters[2] = {};
    parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parameters[0].Constants.ShaderRegister = 0;
    parameters[0].Constants.Num32BitValues = 4;
    parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[1].DescriptorTable.NumDescriptorRanges = 1;
    parameters[1].DescriptorTable.pDescriptorRanges = &range;
    parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_STATIC_SAMPLER_DESC sampler = {};
    sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.ShaderRegister = 0;
    sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;

    D3D12_ROOT_SIGNATURE_DESC signature = {};
    signature.NumParameters = 2;
    signature.pParameters = parameters;
    signature.NumStaticSamplers = 1;
    signature.pStaticSamplers = &sampler;
    signature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ComPtr<ID3DBlob> serialized;
    if (FAILED(::D3D12SerializeRootSignature(&signature, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &errors)))
    {
      return false;
    }

    if (FAILED(device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(), IID_PPV_ARGS(&root))))
    {
      return false;
    }

    D3D12_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 2, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 3, DXGI_FORMAT_R32G32_FLOAT, 0, 32, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 40, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineDesc = {};
    pipelineDesc.pRootSignature = root.Get();
    pipelineDesc.VS = {vertexShader->GetBufferPointer(), vertexShader->GetBufferSize()};
    pipelineDesc.PS = {pixelShader->GetBufferPointer(), pixelShader->GetBufferSize()};
    pipelineDesc.BlendState.RenderTarget[0].BlendEnable = TRUE;
    pipelineDesc.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    pipelineDesc.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    pipelineDesc.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    pipelineDesc.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
    pipelineDesc.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
    pipelineDesc.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    pipelineDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pipelineDesc.SampleMask = UINT_MAX;
    pipelineDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pipelineDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pipelineDesc.RasterizerState.DepthClipEnable = TRUE;
    pipelineDesc.InputLayout = {layout, 6};
    pipelineDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pipelineDesc.NumRenderTargets = 1;
    pipelineDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    pipelineDesc.SampleDesc.Count = 1;

    return SUCCEEDED(device->CreateGraphicsPipelineState(&pipelineDesc, IID_PPV_ARGS(&pipeline)));
  }

  bool CRenderer::Impl::CreateWhite()
  {
    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC description = {};
    description.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    description.Width = 1;
    description.Height = 1;
    description.DepthOrArraySize = 1;
    description.MipLevels = 1;
    description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;

    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &description, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&white))))
    {
      return false;
    }

    const std::uint8_t pixel[4] = {255, 255, 255, 255};
    uploadAllocator->Reset();
    uploadCommands->Reset(uploadAllocator.Get(), nullptr);
    CopyTexture(uploadCommands.Get(), white.Get(), pixel, 0);

    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COPY_DEST;
    Transition(uploadCommands.Get(), white.Get(), state, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    uploadCommands->Close();
    ID3D12CommandList *lists[] = {uploadCommands.Get()};
    queue->ExecuteCommandLists(1, lists);
    WaitForGpu();

    D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
    view.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    view.Texture2D.MipLevels = 1;
    device->CreateShaderResourceView(white.Get(), &view, srvHeap->GetCPUDescriptorHandleForHeapStart());
    return true;
  }

  bool CRenderer::Impl::SetImage(const std::uint8_t *rgba, int sourceWidth, int sourceHeight)
  {
    if (!device || !textureUpload || !rgba || sourceWidth <= 0 || sourceHeight <= 0)
    {
      return false;
    }

    const UINT64 bytes = static_cast<UINT64>(sourceWidth) * static_cast<UINT64>(sourceHeight) * 4ull;
    if (bytes > 64ull * 1024ull * 1024ull)
    {
      return false;
    }

    const bool sameSize = image && imageWidth == sourceWidth && imageHeight == sourceHeight;
    if (!sameSize)
    {
      image.Reset();

      D3D12_HEAP_PROPERTIES heap = {};
      heap.Type = D3D12_HEAP_TYPE_DEFAULT;

      D3D12_RESOURCE_DESC description = {};
      description.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
      description.Width = static_cast<UINT64>(sourceWidth);
      description.Height = static_cast<UINT>(sourceHeight);
      description.DepthOrArraySize = 1;
      description.MipLevels = 1;
      description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
      description.SampleDesc.Count = 1;

      if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &description, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&image))))
      {
        return false;
      }

      imageState = D3D12_RESOURCE_STATE_COPY_DEST;
      imageWidth = sourceWidth;
      imageHeight = sourceHeight;
    }

    uploadAllocator->Reset();
    uploadCommands->Reset(uploadAllocator.Get(), nullptr);
    if (imageState != D3D12_RESOURCE_STATE_COPY_DEST)
    {
      Transition(uploadCommands.Get(), image.Get(), imageState, D3D12_RESOURCE_STATE_COPY_DEST);
    }

    CopyTexture(uploadCommands.Get(), image.Get(), rgba, 0);
    Transition(uploadCommands.Get(), image.Get(), imageState, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    uploadCommands->Close();
    ID3D12CommandList *lists[] = {uploadCommands.Get()};
    queue->ExecuteCommandLists(1, lists);
    WaitForGpu();

    if (!sameSize)
    {
      D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
      view.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
      view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
      view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
      view.Texture2D.MipLevels = 1;

      D3D12_CPU_DESCRIPTOR_HANDLE cpu = srvHeap->GetCPUDescriptorHandleForHeapStart();
      cpu.ptr += static_cast<UINT64>(kImageSrv) * srvSize;
      device->CreateShaderResourceView(image.Get(), &view, cpu);
    }

    return true;
  }

  void CRenderer::Impl::SampleBackdrop()
  {
    const ULONGLONG now = ::GetTickCount64();
    if (backdropTick != 0 && now - backdropTick < 125)
    {
      return;
    }

    if (!window)
    {
      return;
    }

    HWND behind = backdropSource;
    if (!behind)
    {
      behind = ::GetWindow(window, GW_HWNDNEXT);
      while (behind)
      {
        if (::IsWindowVisible(behind) && !::IsIconic(behind))
        {
          RECT bounds = {};
          if (::GetWindowRect(behind, &bounds) && bounds.right - bounds.left > 32 && bounds.bottom - bounds.top > 32)
          {
            break;
          }
        }

        behind = ::GetWindow(behind, GW_HWNDNEXT);
      }
    }

    if (!behind)
    {
      return;
    }

    RECT client = {};
    ::GetClientRect(behind, &client);
    const int sourceWidth = client.right - client.left;
    const int sourceHeight = client.bottom - client.top;
    if (sourceWidth <= 0 || sourceHeight <= 0)
    {
      return;
    }

    HDC windowDC = ::GetDC(behind);
    HDC memoryDC = ::CreateCompatibleDC(windowDC);
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = sourceWidth;
    info.bmiHeader.biHeight = -sourceHeight;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    void *bits = nullptr;
    HBITMAP bitmap = ::CreateDIBSection(memoryDC, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ previous = ::SelectObject(memoryDC, bitmap);
    const BOOL painted = ::PrintWindow(behind, memoryDC, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    if (!painted)
    {
      ::BitBlt(memoryDC, 0, 0, sourceWidth, sourceHeight, windowDC, 0, 0, SRCCOPY);
    }

    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(sourceWidth) * sourceHeight * 4);
    const auto *source = static_cast<const std::uint8_t *>(bits);
    if (source)
    {
      for (int pixel = 0; pixel < sourceWidth * sourceHeight; ++pixel)
      {
        pixels[pixel * 4 + 0] = source[pixel * 4 + 2];
        pixels[pixel * 4 + 1] = source[pixel * 4 + 1];
        pixels[pixel * 4 + 2] = source[pixel * 4 + 0];
        pixels[pixel * 4 + 3] = 255;
      }

      if (SetImage(pixels.data(), sourceWidth, sourceHeight))
      {
        backdropTick = now;
      }
    }

    ::SelectObject(memoryDC, previous);
    ::DeleteObject(bitmap);
    ::DeleteDC(memoryDC);
    ::ReleaseDC(behind, windowDC);
  }

  bool CRenderer::Impl::EnsureScene()
  {
    if (scene)
    {
      const D3D12_RESOURCE_DESC existing = scene->GetDesc();
      if (existing.Width == width && existing.Height == height)
      {
        return true;
      }

      scene.Reset();
    }

    if (!device || width == 0 || height == 0)
    {
      return false;
    }

    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC description = {};
    description.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    description.Width = width;
    description.Height = height;
    description.DepthOrArraySize = 1;
    description.MipLevels = 1;
    description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;

    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &description, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&scene))))
    {
      return false;
    }

    sceneState = D3D12_RESOURCE_STATE_COPY_DEST;

    D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
    view.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    view.Texture2D.MipLevels = 1;

    D3D12_CPU_DESCRIPTOR_HANDLE cpu = srvHeap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += static_cast<UINT64>(kSceneSrv) * srvSize;
    device->CreateShaderResourceView(scene.Get(), &view, cpu);
    return true;
  }

  void CRenderer::Impl::CaptureScene()
  {
    if (!inFrame || !EnsureScene())
    {
      return;
    }

    Flush();

    const UINT frame = frameIndex;
    commands->OMSetRenderTargets(0, nullptr, FALSE, nullptr);
    Transition(commands.Get(), targets[frame].Get(), targetState[frame], D3D12_RESOURCE_STATE_COPY_SOURCE);
    Transition(commands.Get(), scene.Get(), sceneState, D3D12_RESOURCE_STATE_COPY_DEST);
    commands->CopyResource(scene.Get(), targets[frame].Get());
    Transition(commands.Get(), scene.Get(), sceneState, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    Transition(commands.Get(), targets[frame].Get(), targetState[frame], D3D12_RESOURCE_STATE_RENDER_TARGET);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += static_cast<UINT64>(frame) * rtvSize;
    commands->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    commands->SetPipelineState(pipeline.Get());
    commands->SetGraphicsRootSignature(root.Get());

    ID3D12DescriptorHeap *heaps[] = {srvHeap.Get()};
    commands->SetDescriptorHeaps(1, heaps);
    commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    D3D12_VIEWPORT viewport = {0.f, 0.f, static_cast<float>(width), static_cast<float>(height), 0.f, 1.f};
    D3D12_RECT scissor = {0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    commands->RSSetViewports(1, &viewport);
    commands->RSSetScissorRects(1, &scissor);

    const float screen[4] = {static_cast<float>(width), static_cast<float>(height), time, 0.f};
    commands->SetGraphicsRoot32BitConstants(0, 4, screen, 0);
    boundSrv = -1;
  }

  void CRenderer::Impl::ReleaseTargets()
  {
    for (int i = 0; i < kFrames; ++i)
    {
      targets[i].Reset();
      targetState[i] = D3D12_RESOURCE_STATE_PRESENT;
    }

    scene.Reset();
  }

  bool CRenderer::Impl::CreateDevice(HWND target)
  {
    window = target;

    ComPtr<IDXGIFactory4> factory;
    if (FAILED(::CreateDXGIFactory2(0, IID_PPV_ARGS(&factory))))
    {
      return false;
    }

    ComPtr<IDXGIAdapter1> adapter;
    for (UINT index = 0; factory->EnumAdapters1(index, &adapter) != DXGI_ERROR_NOT_FOUND; ++index)
    {
      DXGI_ADAPTER_DESC1 description = {};
      adapter->GetDesc1(&description);
      if (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
      {
        adapter.Reset();
        continue;
      }

      if (SUCCEEDED(::D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))))
      {
        break;
      }

      adapter.Reset();
      device.Reset();
    }

    if (!device && FAILED(::D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))))
    {
      return false;
    }

    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue))))
    {
      return false;
    }

    RECT client = {};
    ::GetClientRect(target, &client);
    width = std::max<UINT>(1, client.right - client.left);
    height = std::max<UINT>(1, client.bottom - client.top);

    DXGI_SWAP_CHAIN_DESC1 swapDesc = {};
    swapDesc.Width = width;
    swapDesc.Height = height;
    swapDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapDesc.SampleDesc.Count = 1;
    swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapDesc.BufferCount = kFrames;
    swapDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapDesc.Scaling = DXGI_SCALING_STRETCH;

    ComPtr<IDXGISwapChain1> swap1;
    if (FAILED(factory->CreateSwapChainForHwnd(queue.Get(), target, &swapDesc, nullptr, nullptr, &swap1)))
    {
      return false;
    }

    factory->MakeWindowAssociation(target, DXGI_MWA_NO_ALT_ENTER);
    swap1.As(&swap);
    frameIndex = swap->GetCurrentBackBufferIndex();

    D3D12_DESCRIPTOR_HEAP_DESC rtvDesc = {};
    rtvDesc.NumDescriptors = kFrames;
    rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    if (FAILED(device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&rtvHeap))))
    {
      return false;
    }
    rtvSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_DESCRIPTOR_HEAP_DESC srvDesc = {};
    srvDesc.NumDescriptors = kMaxPages + 3;
    srvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(device->CreateDescriptorHeap(&srvDesc, IID_PPV_ARGS(&srvHeap))))
    {
      return false;
    }
    srvSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT index = 0; index < kFrames; ++index)
    {
      if (FAILED(swap->GetBuffer(index, IID_PPV_ARGS(&targets[index]))))
      {
        return false;
      }

      device->CreateRenderTargetView(targets[index].Get(), nullptr, rtv);
      rtv.ptr += rtvSize;
      targetState[index] = D3D12_RESOURCE_STATE_PRESENT;

      if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocators[index]))))
      {
        return false;
      }
    }

    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocators[0].Get(), nullptr, IID_PPV_ARGS(&commands))))
    {
      return false;
    }
    commands->Close();

    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&uploadAllocator))))
    {
      return false;
    }

    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, uploadAllocator.Get(), nullptr, IID_PPV_ARGS(&uploadCommands))))
    {
      return false;
    }
    uploadCommands->Close();

    if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))))
    {
      return false;
    }

    fenceEvent = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!fenceEvent)
    {
      return false;
    }

    D3D12_HEAP_PROPERTIES uploadHeap = {};
    uploadHeap.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC buffer = {};
    buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer.Width = kMaxVertices * sizeof(Vertex);
    buffer.Height = 1;
    buffer.DepthOrArraySize = 1;
    buffer.MipLevels = 1;
    buffer.SampleDesc.Count = 1;
    buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    for (int index = 0; index < kFrames; ++index)
    {
      if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&vertices[index]))))
      {
        return false;
      }

      vertices[index]->Map(0, nullptr, reinterpret_cast<void **>(&mapped[index]));
    }

    buffer.Width = 64ull * 1024ull * 1024ull;
    if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&textureUpload))))
    {
      return false;
    }

    if (!CreatePipeline() || !CreateWhite())
    {
      return false;
    }

    for (AtlasPage &page : pages)
    {
      page.texture.Reset();
      if (!CreatePageTexture(page))
      {
        return false;
      }
      page.dirty = true;
    }

    UploadDirty();
    INPUT.Attach(target);
    return true;
  }

  CRenderer::CRenderer() : m_impl(std::make_unique<Impl>())
  {
    m_impl->fonts.emplace_back();
  }

  CRenderer::~CRenderer()
  {
    Shutdown();
  }

  bool CRenderer::Initialize(HWND window)
  {
    if (!window || !m_impl)
    {
      return false;
    }

    Shutdown();
    m_impl = std::make_unique<Impl>();
    m_impl->fonts.emplace_back();
    m_impl->EnsureFactory();
    return m_impl->CreateDevice(window);
  }

  bool CRenderer::Initialize(int width, int height, const wchar_t *title)
  {
    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &CRenderer::WndProc;
    windowClass.hInstance = ::GetModuleHandleW(nullptr);
    windowClass.hCursor = ::LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = L"FGUI_D3D12";
    ::RegisterClassExW(&windowClass);

    RECT bounds = {0, 0, width, height};
    ::AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);

    HWND window = ::CreateWindowExW(0, windowClass.lpszClassName, title ? title : L"FGUI", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left, bounds.bottom - bounds.top, nullptr, nullptr, windowClass.hInstance, this);

    if (!window)
    {
      return false;
    }

    if (!Initialize(window))
    {
      ::DestroyWindow(window);
      return false;
    }

    m_impl->ownsWindow = true;
    ::ShowWindow(window, SW_SHOW);
    ::UpdateWindow(window);
    return true;
  }

  void CRenderer::Shutdown()
  {
    if (!m_impl)
    {
      return;
    }

    m_impl->WaitForGpu();

    for (int index = 0; index < kFrames; ++index)
    {
      if (m_impl->vertices[index])
      {
        m_impl->vertices[index]->Unmap(0, nullptr);
      }
      m_impl->mapped[index] = nullptr;
    }

    if (m_impl->fenceEvent)
    {
      ::CloseHandle(m_impl->fenceEvent);
      m_impl->fenceEvent = nullptr;
    }

    const HWND window = m_impl->ownsWindow ? m_impl->window : nullptr;
    m_impl = std::make_unique<Impl>();
    m_impl->fonts.emplace_back();

    if (window)
    {
      ::DestroyWindow(window);
    }
  }

  void CRenderer::Resize(unsigned int width, unsigned int height)
  {
    if (!m_impl || !m_impl->swap || width == 0 || height == 0)
    {
      return;
    }

    if (width == m_impl->width && height == m_impl->height)
    {
      return;
    }

    if (m_impl->inFrame)
    {
      EndFrame();
    }

    m_impl->WaitForGpu();
    m_impl->ReleaseTargets();

    if (FAILED(m_impl->swap->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0)))
    {
      return;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_impl->rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT index = 0; index < kFrames; ++index)
    {
      m_impl->swap->GetBuffer(index, IID_PPV_ARGS(&m_impl->targets[index]));
      m_impl->device->CreateRenderTargetView(m_impl->targets[index].Get(), nullptr, rtv);
      rtv.ptr += m_impl->rtvSize;
      m_impl->targetState[index] = D3D12_RESOURCE_STATE_PRESENT;
    }

    m_impl->frameIndex = m_impl->swap->GetCurrentBackBufferIndex();
    m_impl->width = width;
    m_impl->height = height;
  }

  bool CRenderer::PumpMessages()
  {
    MSG message = {};
    while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
      if (message.message == WM_QUIT)
      {
        return false;
      }

      ::TranslateMessage(&message);
      ::DispatchMessageW(&message);
    }

    return true;
  }

  void CRenderer::BeginFrame(COLOR clear)
  {
    if (!m_impl || !m_impl->device || m_impl->inFrame || m_impl->width == 0 || m_impl->height == 0)
    {
      return;
    }

    m_impl->SampleBackdrop();

    const UINT frame = m_impl->frameIndex;
    m_impl->Wait(m_impl->fenceValues[frame]);
    m_impl->allocators[frame]->Reset();
    m_impl->commands->Reset(m_impl->allocators[frame].Get(), m_impl->pipeline.Get());

    m_impl->Transition(m_impl->commands.Get(), m_impl->targets[frame].Get(), m_impl->targetState[frame], D3D12_RESOURCE_STATE_RENDER_TARGET);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_impl->rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += static_cast<UINT64>(frame) * m_impl->rtvSize;

    const float color[4] = {clear.m_ucRed / 255.f, clear.m_ucGreen / 255.f, clear.m_ucBlue / 255.f, clear.m_ucAlpha / 255.f};
    m_impl->commands->ClearRenderTargetView(rtv, color, 0, nullptr);
    m_impl->commands->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

    D3D12_VIEWPORT viewport = {0.f, 0.f, static_cast<float>(m_impl->width), static_cast<float>(m_impl->height), 0.f, 1.f};
    D3D12_RECT scissor = {0, 0, static_cast<LONG>(m_impl->width), static_cast<LONG>(m_impl->height)};
    m_impl->commands->RSSetViewports(1, &viewport);
    m_impl->commands->RSSetScissorRects(1, &scissor);
    m_impl->commands->SetGraphicsRootSignature(m_impl->root.Get());

    ID3D12DescriptorHeap *heaps[] = {m_impl->srvHeap.Get()};
    m_impl->commands->SetDescriptorHeaps(1, heaps);
    m_impl->commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    if (m_impl->clockFreq.QuadPart == 0)
    {
      ::QueryPerformanceFrequency(&m_impl->clockFreq);
      ::QueryPerformanceCounter(&m_impl->clockStart);
    }

    LARGE_INTEGER now = {};
    ::QueryPerformanceCounter(&now);
    m_impl->time = static_cast<float>(static_cast<double>(now.QuadPart - m_impl->clockStart.QuadPart) / static_cast<double>(m_impl->clockFreq.QuadPart));

    const float screen[4] = {static_cast<float>(m_impl->width), static_cast<float>(m_impl->height), m_impl->time, 0.f};
    m_impl->commands->SetGraphicsRoot32BitConstants(0, 4, screen, 0);

    m_impl->vertexCursor = 0;
    m_impl->boundSrv = -1;
    m_impl->batch.clear();
    m_impl->clipDepth = 0;
    m_impl->inFrame = true;

    if (m_impl->image)
    {
      m_impl->UseSrv(kImageSrv);
      m_impl->Quad(0.f, 0.f, static_cast<float>(m_impl->width), static_cast<float>(m_impl->height), 0.f, 0.f, 1.f, 1.f, 0xFFFFFFFFu, 0.f, 5.f);
    }
  }

  void CRenderer::EndFrame()
  {
    if (!m_impl || !m_impl->inFrame)
    {
      return;
    }

    m_impl->UploadDirty();
    m_impl->Flush();

    const UINT frame = m_impl->frameIndex;
    m_impl->Transition(m_impl->commands.Get(), m_impl->targets[frame].Get(), m_impl->targetState[frame], D3D12_RESOURCE_STATE_PRESENT);
    m_impl->commands->Close();

    ID3D12CommandList *lists[] = {m_impl->commands.Get()};
    m_impl->queue->ExecuteCommandLists(1, lists);
    m_impl->swap->Present(1, 0);

    m_impl->fenceValues[frame] = ++m_impl->fenceValue;
    m_impl->queue->Signal(m_impl->fence.Get(), m_impl->fenceValues[frame]);
    m_impl->frameIndex = m_impl->swap->GetCurrentBackBufferIndex();
    m_impl->inFrame = false;
  }

  void CRenderer::PushClip(int x, int y, int width, int height)
  {
    if (m_impl)
    {
      m_impl->PushClip(x, y, width, height);
    }
  }

  void CRenderer::PopClip()
  {
    if (m_impl)
    {
      m_impl->PopClip();
    }
  }

  HWND CRenderer::Window() const
  {
    return m_impl ? m_impl->window : nullptr;
  }

  void CRenderer::SetBackdrop(HWND window)
  {
    if (m_impl)
    {
      m_impl->backdropSource = window;
    }
  }

  void CRenderer::CreateFont(FONT &font, const std::string &family, int size, int flags, bool bold)
  {
    font = 0;
    if (!m_impl || !m_impl->EnsureFactory())
    {
      return;
    }

    size = std::max(size, 1);
    for (std::size_t index = 1; index < m_impl->fonts.size(); ++index)
    {
      const FontData &existing = m_impl->fonts[index];
      if (existing.family == family && existing.size == static_cast<float>(size) && existing.flags == flags && existing.bold == bold)
      {
        font = static_cast<FONT>(index);
        return;
      }
    }

    ComPtr<IDWriteFontCollection> collection;
    if (FAILED(m_impl->dwrite->GetSystemFontCollection(&collection)))
    {
      return;
    }

    UINT32 familyIndex = 0;
    BOOL exists = FALSE;
    const std::wstring requested = Widen(family);
    if (!requested.empty())
    {
      collection->FindFamilyName(requested.c_str(), &familyIndex, &exists);
    }

    if (!exists)
    {
      collection->FindFamilyName(L"Segoe UI", &familyIndex, &exists);
    }

    if (!exists && collection->GetFontFamilyCount() == 0)
    {
      return;
    }

    ComPtr<IDWriteFontFamily> fontFamily;
    if (FAILED(collection->GetFontFamily(familyIndex, &fontFamily)))
    {
      return;
    }

    ComPtr<IDWriteFont> match;
    if (FAILED(fontFamily->GetFirstMatchingFont(bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_REGULAR, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &match)))
    {
      return;
    }

    FontData data;
    if (FAILED(match->CreateFontFace(&data.face)))
    {
      return;
    }

    DWRITE_FONT_METRICS metrics = {};
    data.face->GetMetrics(&metrics);
    data.designUnits = std::max<std::uint32_t>(1, metrics.designUnitsPerEm);
    data.size = static_cast<float>(size);
    const float scale = data.size / static_cast<float>(data.designUnits);
    data.ascent = metrics.ascent * scale;
    data.lineHeight = (metrics.ascent + metrics.descent + metrics.lineGap) * scale;
    if (data.lineHeight < 1.f)
    {
      data.lineHeight = data.size;
    }
    data.family = family;
    data.flags = flags;
    data.bold = bold;

    m_impl->fonts.push_back(std::move(data));
    font = static_cast<FONT>(m_impl->fonts.size() - 1);

    for (std::uint32_t codepoint = 32; codepoint < 127; ++codepoint)
    {
      m_impl->EnsureGlyph(m_impl->fonts[font], codepoint);
    }

    m_impl->UploadDirty();
  }

  FONT CRenderer::BoldFont(FONT font)
  {
    if (!m_impl || font == 0 || font >= m_impl->fonts.size())
    {
      return font;
    }

    const FontData &data = m_impl->fonts[font];
    if (data.bold)
    {
      return font;
    }

    FONT bold = 0;
    CreateFont(bold, data.family, static_cast<int>(data.size), data.flags, true);
    return bold != 0 ? bold : font;
  }

  DIMENSION CRenderer::GetScreenSize() const
  {
    if (!m_impl)
    {
      return {0, 0};
    }

    return {static_cast<int>(m_impl->width), static_cast<int>(m_impl->height)};
  }

  DIMENSION CRenderer::GetTextSize(FONT font, const std::string &text)
  {
    if (!m_impl || font == 0 || font >= m_impl->fonts.size())
    {
      return {0, 0};
    }

    FontData &face = m_impl->fonts[font];
    float width = 0.f;
    float maxWidth = 0.f;
    int lines = 1;

    for (std::size_t index = 0; index < text.size();)
    {
      const std::uint32_t codepoint = DecodeUtf8(text, index);
      if (codepoint == '\n')
      {
        maxWidth = std::max(maxWidth, width);
        width = 0.f;
        ++lines;
        continue;
      }

      if (codepoint == '\r')
      {
        continue;
      }

      width += m_impl->EnsureGlyph(face, codepoint).advance;
    }

    maxWidth = std::max(maxWidth, width);
    m_impl->UploadDirty();
    return {static_cast<int>(std::ceil(maxWidth)), static_cast<int>(std::ceil(face.lineHeight * static_cast<float>(lines)))};
  }

  void CRenderer::Rectangle(int x, int y, int width, int height, COLOR color)
  {
    if (!m_impl || !m_impl->inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    m_impl->UploadDirty();
    m_impl->UseSrv(0);
    m_impl->Quad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.f, 0.f, 1.f, 1.f, PackColor(color));
  }

  void CRenderer::Outline(int x, int y, int width, int height, COLOR color)
  {
    if (width <= 0 || height <= 0)
    {
      return;
    }

    Rectangle(x, y, width, 1, color);
    Rectangle(x, y + height - 1, width, 1, color);
    Rectangle(x, y, 1, height, color);
    Rectangle(x + width - 1, y, 1, height, color);
  }

  void CRenderer::Gradient(int x, int y, int width, int height, COLOR first, COLOR second, bool horizontal)
  {
    if (!m_impl || !m_impl->inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    const std::uint32_t a = PackColor(first);
    const std::uint32_t b = PackColor(second);
    m_impl->UploadDirty();
    m_impl->UseSrv(0);

    if (horizontal)
    {
      m_impl->ColoredQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, b, b, a, 0.f, 0.f);
    }
    else
    {
      m_impl->ColoredQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, a, b, b, 0.f, 0.f);
    }
  }

  void CRenderer::RoundedRectangle(int x, int y, int width, int height, int radius, COLOR color, bool glass, int corners)
  {
    if (!m_impl || !m_impl->inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    m_impl->UploadDirty();
    m_impl->UseSrv(0);
    const float mode = (glass ? 2.f : 0.f) + static_cast<float>(corners) * 10.f;
    m_impl->Quad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.f, 0.f, 1.f, 1.f, PackColor(color), static_cast<float>(radius), mode);
  }

  void CRenderer::RoundedBlurredRectangle(int x, int y, int width, int height, int radius, COLOR tint)
  {
    if (!m_impl || !m_impl->inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    m_impl->CaptureScene();
    if (!m_impl->scene)
    {
      if (radius > 0)
      {
        RoundedRectangle(x, y, width, height, radius, tint, true);
      }
      else
      {
        Rectangle(x, y, width, height, tint);
      }
      return;
    }

    m_impl->UseSrv(kSceneSrv);
    m_impl->Quad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.f, 0.f, 1.f, 1.f, PackColor(tint), static_cast<float>(radius), 4.f);
  }

  void CRenderer::BlurredRectangle(int x, int y, int width, int height, COLOR tint)
  {
    RoundedBlurredRectangle(x, y, width, height, 0, tint);
  }

  void CRenderer::RoundedGradient(int x, int y, int width, int height, int radius, COLOR first, COLOR second, bool horizontal, bool glass, int corners)
  {
    if (!m_impl || !m_impl->inFrame || width <= 0 || height <= 0)
    {
      return;
    }

    const std::uint32_t a = PackColor(first);
    const std::uint32_t b = PackColor(second);
    const float mode = (glass ? 2.f : 0.f) + static_cast<float>(corners) * 10.f;
    m_impl->UploadDirty();
    m_impl->UseSrv(0);

    if (horizontal)
    {
      m_impl->ColoredQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, b, b, a, static_cast<float>(radius), mode);
    }
    else
    {
      m_impl->ColoredQuad(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), a, a, b, b, static_cast<float>(radius), mode);
    }
  }

  void CRenderer::Line(int x1, int y1, int x2, int y2, COLOR color)
  {
    if (!m_impl || !m_impl->inFrame)
    {
      return;
    }

    const float dx = static_cast<float>(x2 - x1);
    const float dy = static_cast<float>(y2 - y1);
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.5f)
    {
      Rectangle(x1, y1, 1, 1, color);
      return;
    }

    const float px = -dy / length * 0.5f;
    const float py = dx / length * 0.5f;
    const float x1f = static_cast<float>(x1);
    const float y1f = static_cast<float>(y1);
    const float x2f = static_cast<float>(x2);
    const float y2f = static_cast<float>(y2);
    const std::uint32_t packed = PackColor(color);

    m_impl->UploadDirty();
    m_impl->UseSrv(0);
    if (m_impl->batch.size() + 6 > kMaxVertices)
    {
      m_impl->Flush();
    }

    const Vertex corners[4] = {
        {x1f + px, y1f + py, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
        {x1f - px, y1f - py, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
        {x2f - px, y2f - py, 1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
        {x2f + px, y2f + py, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, packed},
    };

    m_impl->batch.push_back(corners[0]);
    m_impl->batch.push_back(corners[1]);
    m_impl->batch.push_back(corners[2]);
    m_impl->batch.push_back(corners[0]);
    m_impl->batch.push_back(corners[2]);
    m_impl->batch.push_back(corners[3]);
  }

  void CRenderer::Text(int x, int y, FONT font, COLOR color, const std::string &text)
  {
    if (!m_impl || !m_impl->inFrame || font == 0 || font >= m_impl->fonts.size() || text.empty())
    {
      return;
    }

    FontData &face = m_impl->fonts[font];
    std::vector<std::uint32_t> codepoints;
    codepoints.reserve(text.size());
    for (std::size_t index = 0; index < text.size();)
    {
      codepoints.push_back(DecodeUtf8(text, index));
    }

    for (std::uint32_t codepoint : codepoints)
    {
      if (codepoint != '\n' && codepoint != '\r')
      {
        m_impl->EnsureGlyph(face, codepoint);
      }
    }

    m_impl->UploadDirty();

    float penX = static_cast<float>(x);
    float baseline = static_cast<float>(y) + face.ascent;
    const std::uint32_t packed = PackColor(color);

    for (std::uint32_t codepoint : codepoints)
    {
      if (codepoint == '\n')
      {
        penX = static_cast<float>(x);
        baseline += face.lineHeight;
        continue;
      }

      if (codepoint == '\r')
      {
        continue;
      }

      const Glyph &glyph = face.glyphs[codepoint];
      if (glyph.width > 0.f && glyph.page >= 0 && glyph.page < static_cast<int>(m_impl->pages.size()))
      {
        m_impl->UseSrv(m_impl->pages[glyph.page].srv);
        m_impl->Quad(penX + glyph.bearingX, baseline + glyph.bearingY, glyph.width, glyph.height, glyph.u0, glyph.v0, glyph.u1, glyph.v1, packed);
      }

      penX += glyph.advance;
    }
  }

  LRESULT CALLBACK CRenderer::WndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
  {
    if (message == WM_NCCREATE)
    {
      const auto created = reinterpret_cast<CREATESTRUCTW *>(lparam);
      ::SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created->lpCreateParams));
      return ::DefWindowProcW(window, message, wparam, lparam);
    }

    auto *renderer = reinterpret_cast<CRenderer *>(::GetWindowLongPtrW(window, GWLP_USERDATA));
    if (renderer)
    {
      if (message == WM_SIZE && wparam != SIZE_MINIMIZED)
      {
        renderer->Resize(LOWORD(lparam), HIWORD(lparam));
      }
      else if (message == WM_MOUSEWHEEL)
      {
        INPUT.AddWheel(GET_WHEEL_DELTA_WPARAM(wparam));
        return 0;
      }
      else if (message == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT)
      {
        // Widgets draw their own cursor.
        ::SetCursor(nullptr);
        return TRUE;
      }
      else if (message == WM_DESTROY)
      {
        ::PostQuitMessage(0);
        return 0;
      }
    }

    return ::DefWindowProcW(window, message, wparam, lparam);
  }

} // namespace FGUI
