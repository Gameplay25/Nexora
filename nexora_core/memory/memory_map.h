#pragma once

#include <cstdint>
#include <vector>

#include "memory_region.h"

namespace Nexora::Memory {

class MemoryMap {
public:
    bool AddRegion(const MemoryRegion& region);

    const MemoryRegion* FindRegion(
        std::uint64_t address
    ) const;

    bool CheckAccess(
        std::uint64_t address,
        std::uint64_t length,
        MemoryPermission permission
    ) const;

    std::size_t RegionCount() const;

private:
    std::vector<MemoryRegion> regions_;
};

}
