#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Nexora::Memory {

struct MemoryAllocation {
    std::uint64_t address = 0;
    std::size_t size = 0;
    bool active = false;
};

class MemoryAllocator {
public:
    explicit MemoryAllocator(
        std::uint64_t base_address,
        std::size_t size
    );

    bool Allocate(
        std::size_t size,
        std::size_t alignment,
        std::uint64_t& address
    );

    bool Free(std::uint64_t address);

    std::size_t FreeMemory() const;
    std::size_t UsedMemory() const;

private:
    std::uint64_t base_address_;
    std::size_t total_size_;
    std::size_t used_size_ = 0;

    std::vector<MemoryAllocation> allocations_;
};

}
