#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "memory_types.h"

namespace Nexora::Memory {

struct VirtualMapping {
    std::uint64_t virtual_base = 0;
    std::uint64_t physical_base = 0;
    std::uint64_t size = 0;
    MemoryPermission permissions = MemoryPermission::None;
};

class VirtualMemory {
public:
    bool AddMapping(const VirtualMapping& mapping);

    bool Translate(
        std::uint64_t virtual_address,
        std::uint64_t length,
        MemoryPermission permission,
        std::uint64_t& physical_address
    ) const;

    std::size_t MappingCount() const;

private:
    std::vector<VirtualMapping> mappings_;
};

}
