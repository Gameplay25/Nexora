#include "memory_allocator.h"

#include <limits>

namespace Nexora::Memory {

MemoryAllocator::MemoryAllocator(
    std::uint64_t base_address,
    std::size_t size
)
    : base_address_(base_address),
      total_size_(size) {
}

bool MemoryAllocator::Allocate(
    std::size_t size,
    std::size_t alignment,
    std::uint64_t& address
) {
    if (size == 0 || alignment == 0 ||
        (alignment & (alignment - 1)) != 0) {
        return false;
    }

    const auto max_address =
        std::numeric_limits<std::uint64_t>::max();

    if (total_size_ > max_address - base_address_ ||
        used_size_ > total_size_ ||
        size > total_size_ - used_size_) {
        return false;
    }

    std::uint64_t candidate = base_address_;

    while (true) {
        const auto remainder = candidate % alignment;

        if (remainder != 0) {
            const auto adjustment = alignment - remainder;

            if (adjustment > max_address - candidate)
                return false;

            candidate += adjustment;
        }

        const auto offset = candidate - base_address_;

        if (offset > total_size_ ||
            size > total_size_ - offset) {
            return false;
        }

        bool conflict = false;

        for (const auto& allocation : allocations_) {
            if (!allocation.active)
                continue;

            const auto allocation_end =
                allocation.address + allocation.size;

            const auto candidate_end = candidate + size;

            if (candidate < allocation_end &&
                allocation.address < candidate_end) {
                candidate = allocation_end;
                conflict = true;
                break;
            }
        }

        if (conflict)
            continue;

        allocations_.push_back({
            candidate,
            size,
            true
        });

        used_size_ += size;
        address = candidate;

        return true;
    }
}

bool MemoryAllocator::Free(std::uint64_t address) {
    for (auto& allocation : allocations_) {
        if (allocation.active &&
            allocation.address == address) {
            allocation.active = false;
            used_size_ -= allocation.size;
            return true;
        }
    }

    return false;
}

std::size_t MemoryAllocator::FreeMemory() const {
    return total_size_ - used_size_;
}

std::size_t MemoryAllocator::UsedMemory() const {
    return used_size_;
}

}
