//
// FGUI - feature rich graphical user interface
//

#if defined(FGUI_RENDERER_D3D12)

#include "renderer.hpp"
#include "ui_cpu.hpp"
#include "ui_draw.hpp"
#include "../input/input.hpp"
#include "../internal/definitions.hpp"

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

#include <algorithm>
#include <cstring>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dcomp.h>
#include <dxgi1_4.h>
#include <string>
#include <vector>
#include <wrl/client.h>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dcomp.lib")

using Microsoft::WRL::ComPtr;

namespace FGUI
{
  namespace
  {
    constexpr int kFrames = 2;
    constexpr int kMaxSwapImages = 3;

#include "ui_hlsl.hpp"

  } // namespace

  struct PageGpu
  {
    ComPtr<ID3D12Resource> texture;
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COPY_DEST;
  };

  struct CRenderer::Impl
  {
    UiDraw::Gpu draw;
    HWND window = nullptr;
    bool attached = false;
    bool ownsSwapchain = true;
    UINT swapBufferCount = kFrames;
    UINT backBufferIndex = 0;
    UINT cmdIndex = 0;
    UINT width = 0;
    UINT height = 0;
    UINT frameIndex = 0;
    UINT rtvSize = 0;
    UINT srvSize = 0;
    UINT64 fenceValue = 0;
    UINT64 fenceValues[kFrames] = {};
    UINT vertexCursor = 0;

    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swap;
    ComPtr<IDCompositionDevice> dcompDevice;
    ComPtr<IDCompositionTarget> dcompTarget;
    ComPtr<IDCompositionVisual> dcompVisual;
    bool composition = false;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
    ComPtr<ID3D12Resource> targets[kMaxSwapImages];
    D3D12_RESOURCE_STATES targetState[kMaxSwapImages] = {};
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

    std::vector<PageGpu> pageGpu;

    bool CreateDevice(HWND target);
    bool InitAttachedSwapchain(ID3D12Device *deviceIn, ID3D12CommandQueue *queueIn, IDXGISwapChain *swapIn, UINT surfaceWidth, UINT surfaceHeight);
    bool InitGpuResources();
    void ReleaseTargets();
    bool CreatePipeline();
    bool CreateWhite();
    bool CreateAtlasPage(int pageIndex);
    void Transition(ID3D12GraphicsCommandList *list, ID3D12Resource *resource, D3D12_RESOURCE_STATES &state, D3D12_RESOURCE_STATES next);
    void CopyTexture(ID3D12GraphicsCommandList *list, ID3D12Resource *destination, const std::uint8_t *pixels, UINT64 uploadOffset);
    void UploadDirty();
    void Flush();
    void UseSrv(int srv);
    void PushClipScissor(const UiCpu::ClipRect &rect);
    void PopClipScissor();
    void Wait(UINT64 value);
    void WaitForGpu();
    void WireDrawCallbacks();
    void TeardownGpu();
  };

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
    for (std::size_t index = 0; index < draw.state.pages.size(); ++index)
    {
      const auto &page = draw.state.pages[index];
      dirty = dirty || (page.dirty && page.gpuReady && index < pageGpu.size() && pageGpu[index].texture);
    }

    if (!dirty || !textureUpload)
    {
      return;
    }

    WaitForGpu();

    auto record = [&](ID3D12GraphicsCommandList *list) {
      UINT64 offset = 0;
      for (std::size_t index = 0; index < draw.state.pages.size(); ++index)
      {
        auto &cpuPage = draw.state.pages[index];
        if (!cpuPage.dirty || !cpuPage.gpuReady || index >= pageGpu.size())
        {
          continue;
        }

        PageGpu &gpuPage = pageGpu[index];
        if (!gpuPage.texture)
        {
          continue;
        }

        Transition(list, gpuPage.texture.Get(), gpuPage.state, D3D12_RESOURCE_STATE_COPY_DEST);
        CopyTexture(list, gpuPage.texture.Get(), cpuPage.pixels.data(), offset);
        Transition(list, gpuPage.texture.Get(), gpuPage.state, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        cpuPage.dirty = false;

        D3D12_RESOURCE_DESC description = gpuPage.texture->GetDesc();
        UINT rows = 0;
        UINT64 rowSize = 0;
        UINT64 total = 0;
        device->GetCopyableFootprints(&description, 0, 1, offset, nullptr, &rows, &rowSize, &total);
        offset = (offset + total + 511ull) & ~511ull;
      }
    };

    if (draw.state.inFrame)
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
    if (!draw.state.inFrame || draw.state.batch.empty())
    {
      return;
    }

    const UINT bytes = static_cast<UINT>(draw.state.batch.size() * sizeof(UiCpu::Vertex));
    if (vertexCursor + bytes > UiCpu::kMaxVertices * sizeof(UiCpu::Vertex))
    {
      draw.state.batch.clear();
      return;
    }

    const UINT slot = attached ? (cmdIndex % kFrames) : frameIndex;
    std::memcpy(mapped[slot] + vertexCursor, draw.state.batch.data(), bytes);

    D3D12_VERTEX_BUFFER_VIEW view = {};
    view.BufferLocation = vertices[slot]->GetGPUVirtualAddress() + vertexCursor;
    view.SizeInBytes = bytes;
    view.StrideInBytes = sizeof(UiCpu::Vertex);
    commands->IASetVertexBuffers(0, 1, &view);

    const int srv = draw.state.boundSrv < 0 ? 0 : draw.state.boundSrv;
    D3D12_GPU_DESCRIPTOR_HANDLE gpu = srvHeap->GetGPUDescriptorHandleForHeapStart();
    gpu.ptr += static_cast<UINT64>(srv) * srvSize;
    commands->SetGraphicsRootDescriptorTable(1, gpu);
    commands->DrawInstanced(static_cast<UINT>(draw.state.batch.size()), 1, 0, 0);

    vertexCursor += bytes;
    draw.state.batch.clear();
  }

  void CRenderer::Impl::PushClipScissor(const UiCpu::ClipRect &rect)
  {
    D3D12_RECT next = {rect.left, rect.top, rect.right, rect.bottom};
    commands->RSSetScissorRects(1, &next);
  }

  void CRenderer::Impl::PopClipScissor()
  {
    if (draw.state.clipDepth <= 0)
    {
      D3D12_RECT scissor = {0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
      commands->RSSetScissorRects(1, &scissor);
      return;
    }

    const UiCpu::ClipRect &rect = draw.state.clipStack[draw.state.clipDepth - 1];
    PushClipScissor(rect);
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

  bool CRenderer::Impl::CreateAtlasPage(int pageIndex)
  {
    if (!device || pageIndex < 0 || pageIndex >= static_cast<int>(draw.state.pages.size()))
    {
      return false;
    }

    while (static_cast<int>(pageGpu.size()) <= pageIndex)
    {
      pageGpu.push_back({});
    }

    PageGpu &page = pageGpu[static_cast<std::size_t>(pageIndex)];
    if (page.texture)
    {
      return true;
    }

    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC description = {};
    description.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    description.Width = UiCpu::kAtlas;
    description.Height = UiCpu::kAtlas;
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
    draw.state.pages[static_cast<std::size_t>(pageIndex)].dirty = true;

    D3D12_SHADER_RESOURCE_VIEW_DESC view = {};
    view.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    view.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    view.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    view.Texture2D.MipLevels = 1;

    const int srv = draw.state.pages[static_cast<std::size_t>(pageIndex)].srv;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = srvHeap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += static_cast<UINT64>(srv) * srvSize;
    device->CreateShaderResourceView(page.texture.Get(), &view, cpu);
    draw.state.pages[static_cast<std::size_t>(pageIndex)].gpuReady = true;
    return true;
  }

  void CRenderer::Impl::WireDrawCallbacks()
  {
    draw.uploadDirty = [this] { UploadDirty(); };
    draw.flush = [this] { Flush(); };
    draw.useSrv = [this](int srv) { UseSrv(srv); };
    draw.createAtlasPage = [this](int pageIndex) { return CreateAtlasPage(pageIndex); };
    draw.pushClipScissor = [this](const UiCpu::ClipRect &rect) { PushClipScissor(rect); };
    draw.popClipScissor = [this] { PopClipScissor(); };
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
    parameters[0].Constants.Num32BitValues = 2;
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
    pipelineDesc.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_ONE;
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

  void CRenderer::Impl::ReleaseTargets()
  {
    for (int i = 0; i < kMaxSwapImages; ++i)
    {
      targets[i].Reset();
      targetState[i] = D3D12_RESOURCE_STATE_PRESENT;
    }

  }

  bool CRenderer::Impl::InitGpuResources()
  {
    if (!device || !queue || !rtvHeap)
    {
      return false;
    }

    D3D12_DESCRIPTOR_HEAP_DESC srvDesc = {};
    srvDesc.NumDescriptors = UiCpu::kMaxPages + 1;
    srvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(device->CreateDescriptorHeap(&srvDesc, IID_PPV_ARGS(&srvHeap))))
    {
      return false;
    }
    srvSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    for (int index = 0; index < kFrames; ++index)
    {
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
    buffer.Width = UiCpu::kMaxVertices * sizeof(UiCpu::Vertex);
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

    for (std::size_t index = 0; index < draw.state.pages.size(); ++index)
    {
      if (!CreateAtlasPage(static_cast<int>(index)))
      {
        return false;
      }
      draw.state.pages[index].dirty = true;
    }

    draw.state.width = width;
    draw.state.height = height;
    WireDrawCallbacks();
    UploadDirty();
    return true;
  }

  bool CRenderer::Impl::InitAttachedSwapchain(ID3D12Device *deviceIn, ID3D12CommandQueue *queueIn, IDXGISwapChain *swapIn, UINT surfaceWidth, UINT surfaceHeight)
  {
    if (!deviceIn || !queueIn || !swapIn)
    {
      return false;
    }

    device = deviceIn;
    queue = queueIn;
    if (FAILED(swapIn->QueryInterface(IID_PPV_ARGS(&swap))))
    {
      return false;
    }

    attached = true;
    ownsSwapchain = false;
    window = nullptr;
    width = std::max(surfaceWidth, 1u);
    height = std::max(surfaceHeight, 1u);

    DXGI_SWAP_CHAIN_DESC description = {};
    swapIn->GetDesc(&description);
    swapBufferCount = std::min<UINT>(std::max(description.BufferCount, 2u), static_cast<UINT>(kMaxSwapImages));
    backBufferIndex = swap->GetCurrentBackBufferIndex() % swapBufferCount;

    D3D12_DESCRIPTOR_HEAP_DESC rtvDesc = {};
    rtvDesc.NumDescriptors = swapBufferCount;
    rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    if (FAILED(device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&rtvHeap))))
    {
      return false;
    }
    rtvSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT index = 0; index < swapBufferCount; ++index)
    {
      if (FAILED(swap->GetBuffer(index, IID_PPV_ARGS(&targets[index]))))
      {
        return false;
      }

      device->CreateRenderTargetView(targets[index].Get(), nullptr, rtv);
      rtv.ptr += rtvSize;
      targetState[index] = D3D12_RESOURCE_STATE_PRESENT;
    }

    frameIndex = 0;
    return InitGpuResources();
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

    composition = (::GetWindowLongW(target, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP) != 0;

    DXGI_SWAP_CHAIN_DESC1 swapDesc = {};
    swapDesc.Width = width;
    swapDesc.Height = height;
    swapDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapDesc.SampleDesc.Count = 1;
    swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapDesc.BufferCount = kFrames;
    swapDesc.SwapEffect = composition ? DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL : DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapDesc.Scaling = DXGI_SCALING_STRETCH;
    swapDesc.AlphaMode = composition ? DXGI_ALPHA_MODE_PREMULTIPLIED : DXGI_ALPHA_MODE_UNSPECIFIED;

    ComPtr<IDXGISwapChain1> swap1;
    if (composition)
    {
      if (FAILED(factory->CreateSwapChainForComposition(queue.Get(), &swapDesc, nullptr, &swap1)))
      {
        return false;
      }

      if (FAILED(::DCompositionCreateDevice(nullptr, IID_PPV_ARGS(&dcompDevice))) || FAILED(dcompDevice->CreateTargetForHwnd(target, TRUE, &dcompTarget)) || FAILED(dcompDevice->CreateVisual(&dcompVisual)))
      {
        return false;
      }

      dcompVisual->SetContent(swap1.Get());
      dcompTarget->SetRoot(dcompVisual.Get());
      dcompDevice->Commit();
    }
    else if (FAILED(factory->CreateSwapChainForHwnd(queue.Get(), target, &swapDesc, nullptr, nullptr, &swap1)))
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
    }

    attached = false;
    ownsSwapchain = true;
    swapBufferCount = kFrames;
    cmdIndex = 0;

    if (!InitGpuResources())
    {
      return false;
    }

    INPUT.SetSurface(target);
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

  bool CRenderer::Initialize(void *window)
  {
    HWND target = static_cast<HWND>(window);
    if (!target || !m_impl)
    {
      return false;
    }

    Shutdown();
    m_impl->draw.state.fonts.Initialize();
    return m_impl->CreateDevice(target);
  }

  bool CRenderer::AttachD3D12(const D3D12AttachInfo &info)
  {
    if (!m_impl || !info.device || !info.queue || !info.swapchain)
    {
      return false;
    }

    Shutdown();
    m_impl->draw.state.fonts.Initialize();
    return m_impl->InitAttachedSwapchain(reinterpret_cast<ID3D12Device *>(info.device), reinterpret_cast<ID3D12CommandQueue *>(info.queue), reinterpret_cast<IDXGISwapChain *>(info.swapchain), info.width, info.height);
  }

  void CRenderer::SetBackBufferIndex(std::uint32_t index)
  {
    if (!m_impl || m_impl->swapBufferCount == 0)
    {
      return;
    }

    m_impl->backBufferIndex = index % m_impl->swapBufferCount;
  }

  void CRenderer::Impl::TeardownGpu()
  {
    WaitForGpu();

    for (int index = 0; index < kFrames; ++index)
    {
      if (vertices[index] && mapped[index])
      {
        vertices[index]->Unmap(0, nullptr);
      }
      mapped[index] = nullptr;
      vertices[index].Reset();
    }

    if (fenceEvent)
    {
      ::CloseHandle(fenceEvent);
      fenceEvent = nullptr;
    }

    pageGpu.clear();
    white.Reset();
    textureUpload.Reset();
    pipeline.Reset();
    root.Reset();
    commands.Reset();
    uploadCommands.Reset();
    uploadAllocator.Reset();
    for (int index = 0; index < kFrames; ++index)
    {
      allocators[index].Reset();
    }
    ReleaseTargets();
    swap.Reset();
    dcompVisual.Reset();
    dcompTarget.Reset();
    dcompDevice.Reset();
    rtvHeap.Reset();
    srvHeap.Reset();
    fence.Reset();
    queue.Reset();
    device.Reset();
    window = nullptr;
    attached = false;
    ownsSwapchain = true;
    composition = false;
    swapBufferCount = kFrames;
    backBufferIndex = 0;
    cmdIndex = 0;
    width = 0;
    height = 0;
    frameIndex = 0;
    rtvSize = 0;
    srvSize = 0;
    fenceValue = 0;
    vertexCursor = 0;
    for (UINT64 &value : fenceValues)
    {
      value = 0;
    }
    UiCpu::DropGpuPages(draw.state);
  }

  void CRenderer::Shutdown()
  {
    if (!m_impl)
    {
      return;
    }

    m_impl->TeardownGpu();
    m_impl->draw.state.fonts.Initialize();
  }

  void CRenderer::Resize(unsigned int width, unsigned int height)
  {
    if (!m_impl || width == 0 || height == 0)
    {
      return;
    }

    if (width == m_impl->width && height == m_impl->height)
    {
      return;
    }

    if (m_impl->attached)
    {
      m_impl->width = width;
      m_impl->height = height;
      m_impl->draw.state.width = width;
      m_impl->draw.state.height = height;
      return;
    }

    if (!m_impl->swap)
    {
      return;
    }

    if (m_impl->draw.state.inFrame)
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
    for (UINT index = 0; index < m_impl->swapBufferCount; ++index)
    {
      m_impl->swap->GetBuffer(index, IID_PPV_ARGS(&m_impl->targets[index]));
      m_impl->device->CreateRenderTargetView(m_impl->targets[index].Get(), nullptr, rtv);
      rtv.ptr += m_impl->rtvSize;
      m_impl->targetState[index] = D3D12_RESOURCE_STATE_PRESENT;
    }

    m_impl->frameIndex = m_impl->swap->GetCurrentBackBufferIndex();
    m_impl->width = width;
    m_impl->height = height;
    m_impl->draw.state.width = width;
    m_impl->draw.state.height = height;
  }

  void CRenderer::BeginFrame(COLOR clear)
  {
    if (!m_impl || !m_impl->device || m_impl->draw.state.inFrame || m_impl->width == 0 || m_impl->height == 0)
    {
      return;
    }

    const UINT cmdSlot = m_impl->attached ? (m_impl->cmdIndex % kFrames) : m_impl->frameIndex;
    const UINT targetIndex = m_impl->attached ? m_impl->backBufferIndex : m_impl->frameIndex;

    m_impl->Wait(m_impl->fenceValues[cmdSlot]);
    m_impl->allocators[cmdSlot]->Reset();
    m_impl->commands->Reset(m_impl->allocators[cmdSlot].Get(), m_impl->pipeline.Get());

    m_impl->Transition(m_impl->commands.Get(), m_impl->targets[targetIndex].Get(), m_impl->targetState[targetIndex], D3D12_RESOURCE_STATE_RENDER_TARGET);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_impl->rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += static_cast<UINT64>(targetIndex) * m_impl->rtvSize;

    if (!m_impl->attached)
    {
      const float color[4] = {clear.m_ucRed / 255.f, clear.m_ucGreen / 255.f, clear.m_ucBlue / 255.f, clear.m_ucAlpha / 255.f};
      m_impl->commands->ClearRenderTargetView(rtv, color, 0, nullptr);
    }

    m_impl->commands->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

    D3D12_VIEWPORT viewport = {0.f, 0.f, static_cast<float>(m_impl->width), static_cast<float>(m_impl->height), 0.f, 1.f};
    D3D12_RECT scissor = {0, 0, static_cast<LONG>(m_impl->width), static_cast<LONG>(m_impl->height)};
    m_impl->commands->RSSetViewports(1, &viewport);
    m_impl->commands->RSSetScissorRects(1, &scissor);
    m_impl->commands->SetGraphicsRootSignature(m_impl->root.Get());

    ID3D12DescriptorHeap *heaps[] = {m_impl->srvHeap.Get()};
    m_impl->commands->SetDescriptorHeaps(1, heaps);
    m_impl->commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    const float screen[2] = {static_cast<float>(m_impl->width), static_cast<float>(m_impl->height)};
    m_impl->commands->SetGraphicsRoot32BitConstants(0, 2, screen, 0);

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

    const UINT cmdSlot = m_impl->attached ? (m_impl->cmdIndex % kFrames) : m_impl->frameIndex;
    const UINT targetIndex = m_impl->attached ? m_impl->backBufferIndex : m_impl->frameIndex;

    m_impl->Transition(m_impl->commands.Get(), m_impl->targets[targetIndex].Get(), m_impl->targetState[targetIndex], D3D12_RESOURCE_STATE_PRESENT);
    m_impl->commands->Close();

    ID3D12CommandList *lists[] = {m_impl->commands.Get()};
    m_impl->queue->ExecuteCommandLists(1, lists);

    if (m_impl->ownsSwapchain && m_impl->swap)
    {
      m_impl->swap->Present(1, 0);
      m_impl->frameIndex = m_impl->swap->GetCurrentBackBufferIndex();
    }
    else
    {
      ++m_impl->cmdIndex;
    }

    m_impl->fenceValues[cmdSlot] = ++m_impl->fenceValue;
    m_impl->queue->Signal(m_impl->fence.Get(), m_impl->fenceValues[cmdSlot]);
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

#endif // FGUI_RENDERER_D3D12
