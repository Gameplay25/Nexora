#pragma once

#include <cstdint>

#include "memory_types.h"

namespace Nexora::Memory {

struct MemoryRegion {
    std::uint64_t base_address = 0;
    std::uint64_t size = 0;

    RegionType type = RegionType::Unknown;

    MemoryPermission permissions = MemoryPermission::None;

    bool Contains(std::uint64_t address) const {
        return address >= base_address &&
               address - base_address < size;
    }

    bool ContainsRange(
        std::uint64_t address,
        std::uint64_t length
    ) const {
        if (length == 0 || address < base_address) {
            return false;
        }

        const auto offset = address - base_address;

        return offset < size &&
               length <= size - offset;
    }
};

}
