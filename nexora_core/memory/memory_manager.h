#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "memory.h"
#include "memory_map.h"

namespace Nexora::Memory {

class MemoryManager {
public:
    bool AddRegion(const MemoryRegion& region);

    bool Read8(std::uint64_t address, std::uint8_t& value) const;
    bool Write8(std::uint64_t address, std::uint8_t value);

    bool Read16(std::uint64_t address, std::uint16_t& value) const;
    bool Write16(std::uint64_t address, std::uint16_t value);

    bool Read32(std::uint64_t address, std::uint32_t& value) const;
    bool Fetch32(std::uint64_t address, std::uint32_t& instruction) const;
    bool Write32(std::uint64_t address, std::uint32_t value);

    bool Read64(std::uint64_t address, std::uint64_t& value) const;
    bool Write64(std::uint64_t address, std::uint64_t value);

    bool ReadBlock(
        std::uint64_t address,
        std::uint8_t* destination,
        std::size_t size
    ) const;

    bool WriteBlock(
        std::uint64_t address,
        const std::uint8_t* source,
        std::size_t size
    );

    std::size_t RegionCount() const;

private:
    struct RegionStorage {
        std::uint64_t base_address;
        std::unique_ptr<AddressSpace> memory;
    };

    MemoryMap map_;
    std::vector<RegionStorage> storage_;
};

}
