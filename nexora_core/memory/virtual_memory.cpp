#include "virtual_memory.h"

#include <limits>

namespace Nexora::Memory {

bool VirtualMemory::AddMapping(
    const VirtualMapping& mapping
) {
    const auto max_address =
        std::numeric_limits<std::uint64_t>::max();

    if (mapping.size == 0 ||
        mapping.size - 1 > max_address - mapping.virtual_base ||
        mapping.size - 1 > max_address - mapping.physical_base) {
        return false;
    }

    for (const auto& existing : mappings_) {
        bool overlaps = false;

        if (mapping.virtual_base >= existing.virtual_base) {
            overlaps =
                mapping.virtual_base - existing.virtual_base <
                existing.size;
        } else {
            overlaps =
                existing.virtual_base - mapping.virtual_base <
                mapping.size;
        }

        if (overlaps)
            return false;
    }

    mappings_.push_back(mapping);
    return true;
}

bool VirtualMemory::Translate(
    std::uint64_t virtual_address,
    std::uint64_t length,
    MemoryPermission permission,
    std::uint64_t& physical_address
) const {
    if (length == 0)
        return false;

    for (const auto& mapping : mappings_) {
        if (virtual_address < mapping.virtual_base)
            continue;

        const auto offset =
            virtual_address - mapping.virtual_base;

        if (offset >= mapping.size ||
            length > mapping.size - offset) {
            continue;
        }

        if (!HasPermission(mapping.permissions, permission))
            return false;

        physical_address =
            mapping.physical_base + offset;

        return true;
    }

    return false;
}

std::size_t VirtualMemory::MappingCount() const {
    return mappings_.size();
}

}
