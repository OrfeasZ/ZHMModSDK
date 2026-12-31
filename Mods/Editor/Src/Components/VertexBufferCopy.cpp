#include "VertexBufferCopy.h"

#include "Globals.h"
#include "Logging.h"

#include <cstring>

#include <Glacier/ZRender.h>

bool VertexBufferCopy::Begin(Copy& p_Copy, const std::vector<Range>& p_Ranges, const bool p_IsWrite) {
    ID3D12Device* s_Device = Globals::RenderManager->m_pDevice->m_pDevice;

    if (!m_Fence && FAILED(s_Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(m_Fence.ReleaseAndGetPtr())))) {
        return false;
    }

    while (!m_PendingCopies.empty() && m_PendingCopies.front().FenceValue <= m_Fence->GetCompletedValue()) {
        m_PendingCopies.pop_front();
    }

    uint64_t s_Size = 0;

    for (const Range& s_Range : p_Ranges) {
        if (!s_Range.Resource || s_Range.Offset + s_Range.Data.size() > s_Range.Resource->GetDesc().Width) {
            return false;
        }

        s_Size += s_Range.Data.size();
    }

    if (s_Size == 0) {
        return false;
    }

    const D3D12_HEAP_PROPERTIES s_HeapProperties {
        .Type = p_IsWrite ? D3D12_HEAP_TYPE_UPLOAD : D3D12_HEAP_TYPE_READBACK
    };

    const D3D12_RESOURCE_DESC s_BufferDesc {
        .Dimension = D3D12_RESOURCE_DIMENSION_BUFFER,
        .Width = s_Size,
        .Height = 1,
        .DepthOrArraySize = 1,
        .MipLevels = 1,
        .Format = DXGI_FORMAT_UNKNOWN,
        .SampleDesc = {.Count = 1},
        .Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
    };

    if (FAILED(s_Device->CreateCommittedResource(
            &s_HeapProperties, D3D12_HEAP_FLAG_NONE, &s_BufferDesc,
            p_IsWrite ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
            IID_PPV_ARGS(p_Copy.Buffer.ReleaseAndGetPtr())
        )) ||
        FAILED(s_Device->CreateCommandAllocator(
            D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(p_Copy.CommandAllocator.ReleaseAndGetPtr())
        )) ||
        FAILED(s_Device->CreateCommandList(
            0, D3D12_COMMAND_LIST_TYPE_DIRECT, p_Copy.CommandAllocator, nullptr,
            IID_PPV_ARGS(p_Copy.CommandList.ReleaseAndGetPtr())
        ))) {
        return false;
    }

    // Buffers are in the common state between command lists, so they need no barriers.
    uint64_t s_Offset = 0;

    for (const Range& s_Range : p_Ranges) {
        if (p_IsWrite) {
            p_Copy.CommandList->CopyBufferRegion(
                s_Range.Resource, s_Range.Offset, p_Copy.Buffer, s_Offset, s_Range.Data.size()
            );
        }
        else {
            p_Copy.CommandList->CopyBufferRegion(
                p_Copy.Buffer, s_Offset, s_Range.Resource, s_Range.Offset, s_Range.Data.size()
            );
        }

        s_Offset += s_Range.Data.size();
        p_Copy.Resources.emplace_back() = s_Range.Resource;
    }

    return SUCCEEDED(p_Copy.CommandList->Close());
}

bool VertexBufferCopy::Submit(Copy& p_Copy) {
    ID3D12CommandQueue* s_CommandQueue = Globals::RenderManager->m_pDevice->m_pCommandQueue;
    ID3D12CommandList* s_CommandLists[] = {p_Copy.CommandList};

    s_CommandQueue->ExecuteCommandLists(1, s_CommandLists);
    p_Copy.FenceValue = ++m_FenceValue;

    return SUCCEEDED(s_CommandQueue->Signal(m_Fence, p_Copy.FenceValue));
}

bool VertexBufferCopy::Read(std::vector<Range>& p_Ranges) {
    Copy s_Copy;

    if (!Begin(s_Copy, p_Ranges, false)) {
        Logger::Error("[Editor] Failed to record a vertex buffer readback.");
        return false;
    }

    bool s_IsDone = Submit(s_Copy);

    if (s_IsDone) {
        const HANDLE s_Event = CreateEventW(nullptr, FALSE, FALSE, nullptr);

        s_IsDone = s_Event && SUCCEEDED(m_Fence->SetEventOnCompletion(s_Copy.FenceValue, s_Event)) &&
            WaitForSingleObject(s_Event, 2000) == WAIT_OBJECT_0;

        // The GPU could still set the event if we timed out, and D3D12 keeps its own handle for that.
        if (s_Event) {
            CloseHandle(s_Event);
        }
    }

    void* s_Data = nullptr;

    if (!s_IsDone || FAILED(s_Copy.Buffer->Map(0, nullptr, &s_Data))) {
        Logger::Error("[Editor] Failed to read back vertex buffers.");
        m_PendingCopies.push_back(std::move(s_Copy));
        return false;
    }

    const auto* s_Source = static_cast<const uint8_t*>(s_Data);

    for (Range& s_Range : p_Ranges) {
        std::memcpy(s_Range.Data.data(), s_Source, s_Range.Data.size());
        s_Source += s_Range.Data.size();
    }

    const D3D12_RANGE s_WrittenRange {0, 0};
    s_Copy.Buffer->Unmap(0, &s_WrittenRange);

    return true;
}

bool VertexBufferCopy::Write(const std::vector<Range>& p_Ranges) {
    Copy s_Copy;
    void* s_Data = nullptr;
    const D3D12_RANGE s_ReadRange {0, 0};

    if (!Begin(s_Copy, p_Ranges, true) || FAILED(s_Copy.Buffer->Map(0, &s_ReadRange, &s_Data))) {
        Logger::Error("[Editor] Failed to record a vertex buffer upload.");
        return false;
    }

    auto* s_Destination = static_cast<uint8_t*>(s_Data);

    for (const Range& s_Range : p_Ranges) {
        std::memcpy(s_Destination, s_Range.Data.data(), s_Range.Data.size());
        s_Destination += s_Range.Data.size();
    }

    s_Copy.Buffer->Unmap(0, nullptr);

    const bool s_IsDone = Submit(s_Copy);
    m_PendingCopies.push_back(std::move(s_Copy));

    return s_IsDone;
}
