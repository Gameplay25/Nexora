#include "memory_manager.h"

#include <limits>

namespace Nexora::Memory {

bool MemoryManager::AddRegion(const MemoryRegion& region) {
    if (region.size == 0 ||
        region.size > static_cast<std::uint64_t>(
            std::numeric_limits<std::size_t>::max())) {
        return false;
    }

    auto memory = std::make_unique<AddressSpace>(
        static_cast<std::size_t>(region.size)
    );

    if (!map_.AddRegion(region)) {
        return false;
    }

    storage_.push_back({
        region.base_address,
        std::move(memory)
    });

    return true;
}

bool MemoryManager::Read8(
    std::uint64_t address, std::uint8_t& value
) const {
    if (!map_.CheckAccess(address, 1, MemoryPermission::Read))
        return false;

    for (const auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Read8(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Write8(
    std::uint64_t address, std::uint8_t value
) {
    if (!map_.CheckAccess(address, 1, MemoryPermission::Write))
        return false;

    for (auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Write8(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Read16(
    std::uint64_t address, std::uint16_t& value
) const {
    if (!map_.CheckAccess(address, 2, MemoryPermission::Read))
        return false;

    for (const auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Read16(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Write16(
    std::uint64_t address, std::uint16_t value
) {
    if (!map_.CheckAccess(address, 2, MemoryPermission::Write))
        return false;

    for (auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Write16(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Read32(
    std::uint64_t address, std::uint32_t& value
) const {
    if (!map_.CheckAccess(address, 4, MemoryPermission::Read))
        return false;

    for (const auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Read32(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Fetch32(
    std::uint64_t address,
    std::uint32_t& instruction
) const {
    if ((address & 3U) != 0 ||
        !map_.CheckAccess(address, 4, MemoryPermission::Execute)) {
        return false;
    }

    for (const auto& region : storage_) {
        if (address < region.base_address) {
            continue;
        }

        const auto offset = address - region.base_address;

        if (offset <= region.memory->Size() &&
            region.memory->Size() - offset >= 4) {
            return region.memory->Read32(offset, instruction);
        }
    }

    return false;
}

bool MemoryManager::Write32(
    std::uint64_t address, std::uint32_t value
) {
    if (!map_.CheckAccess(address, 4, MemoryPermission::Write))
        return false;

    for (auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Write32(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Read64(
    std::uint64_t address, std::uint64_t& value
) const {
    if (!map_.CheckAccess(address, 8, MemoryPermission::Read))
        return false;

    for (const auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Read64(offset, value);
        }
    }
    return false;
}

bool MemoryManager::Write64(
    std::uint64_t address, std::uint64_t value
) {
    if (!map_.CheckAccess(address, 8, MemoryPermission::Write))
        return false;

    for (auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;
            if (offset < region.memory->Size())
                return region.memory->Write64(offset, value);
        }
    }
    return false;
}

bool MemoryManager::ReadBlock(
    std::uint64_t address,
    std::uint8_t* destination,
    std::size_t size
) const {
    if (size == 0 || destination == nullptr ||
        !map_.CheckAccess(
            address,
            static_cast<std::uint64_t>(size),
            MemoryPermission::Read)) {
        return false;
    }

    for (const auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;

            if (offset <= region.memory->Size() &&
                size <= region.memory->Size() - offset) {
                return region.memory->ReadBlock(
                    offset, destination, size
                );
            }
        }
    }

    return false;
}

bool MemoryManager::WriteBlock(
    std::uint64_t address,
    const std::uint8_t* source,
    std::size_t size
) {
    if (size == 0 || source == nullptr ||
        !map_.CheckAccess(
            address,
            static_cast<std::uint64_t>(size),
            MemoryPermission::Write)) {
        return false;
    }

    for (auto& region : storage_) {
        if (address >= region.base_address) {
            const auto offset = address - region.base_address;

            if (offset <= region.memory->Size() &&
                size <= region.memory->Size() - offset) {
                return region.memory->WriteBlock(
                    offset, source, size
                );
            }
        }
    }

    return false;
}

std::size_t MemoryManager::RegionCount() const {
    return map_.RegionCount();
}

}
