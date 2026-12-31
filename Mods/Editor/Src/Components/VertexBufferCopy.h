#pragma once

#include <Windows.h>

#include <cstdint>
#include <deque>
#include <vector>

#include <directx/d3d12.h>

#include "D3DUtils.h"

// Reads and writes parts of the game's vertex buffers, which are in memory that only the GPU can reach.
class VertexBufferCopy {
public:
    struct Range {
        ID3D12Resource* Resource = nullptr;
        uint64_t Offset = 0;
        std::vector<uint8_t> Data;
    };

    // Fills the data of each range, whose size says how much to read. Waits for the GPU.
    bool Read(std::vector<Range>& p_Ranges);

    // Writes the data of each range before the next frame is drawn.
    bool Write(const std::vector<Range>& p_Ranges);

private:
    struct Copy {
        ScopedD3DRef<ID3D12CommandAllocator> CommandAllocator;
        ScopedD3DRef<ID3D12GraphicsCommandList> CommandList;
        ScopedD3DRef<ID3D12Resource> Buffer;
        std::vector<ScopedD3DRef<ID3D12Resource>> Resources;
        uint64_t FenceValue = 0;
    };

    bool Begin(Copy& p_Copy, const std::vector<Range>& p_Ranges, bool p_IsWrite);
    bool Submit(Copy& p_Copy);

    ScopedD3DRef<ID3D12Fence> m_Fence;
    uint64_t m_FenceValue = 0;

    // The GPU can still be using these.
    std::deque<Copy> m_PendingCopies;
};
