#include "memory_map.h"

#include <limits>

namespace Nexora::Memory {

bool MemoryMap::AddRegion(const MemoryRegion& region) {
    const auto max_address =
        std::numeric_limits<std::uint64_t>::max();

    if (region.size == 0 ||
        region.size - 1 > max_address - region.base_address) {
        return false;
    }

    for (const auto& existing : regions_) {
        if (existing.Contains(region.base_address) ||
            region.Contains(existing.base_address)) {
            return false;
        }
    }

    regions_.push_back(region);
    return true;
}

const MemoryRegion* MemoryMap::FindRegion(
    std::uint64_t address
) const {
    for (const auto& region : regions_) {
        if (region.Contains(address)) {
            return &region;
        }
    }

    return nullptr;
}

bool MemoryMap::CheckAccess(
    std::uint64_t address,
    std::uint64_t length,
    MemoryPermission permission
) const {
    if (length == 0) {
        return false;
    }

    for (const auto& region : regions_) {
        if (region.ContainsRange(address, length)) {
            return HasPermission(region.permissions, permission);
        }
    }

    return false;
}

std::size_t MemoryMap::RegionCount() const {
    return regions_.size();
}

}
