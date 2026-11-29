#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Nexora::Memory {

class AddressSpace {
public:
    explicit AddressSpace(std::size_t size);

    std::size_t Size() const;

    bool Read8(std::uint64_t address, std::uint8_t& value) const;
    bool Write8(std::uint64_t address, std::uint8_t value);

    bool Read16(std::uint64_t address, std::uint16_t& value) const;
    bool Write16(std::uint64_t address, std::uint16_t value);

    bool Read32(std::uint64_t address, std::uint32_t& value) const;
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

private:
    std::vector<std::uint8_t> memory_;
};

}
