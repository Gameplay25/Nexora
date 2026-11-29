#include "memory.h"

#include <algorithm>

namespace Nexora::Memory {

AddressSpace::AddressSpace(std::size_t size)
    : memory_(size, 0) {
}

std::size_t AddressSpace::Size() const {
    return memory_.size();
}

bool AddressSpace::Read8(
    std::uint64_t address,
    std::uint8_t& value
) const {
    if (address >= memory_.size())
        return false;

    value = memory_[static_cast<std::size_t>(address)];
    return true;
}

bool AddressSpace::Write8(
    std::uint64_t address,
    std::uint8_t value
) {
    if (address >= memory_.size())
        return false;

    memory_[static_cast<std::size_t>(address)] = value;
    return true;
}

bool AddressSpace::Read16(
    std::uint64_t address,
    std::uint16_t& value
) const {
    if (address > memory_.size() ||
        memory_.size() - static_cast<std::size_t>(address) < 2)
        return false;

    value = 0;

    for (int i = 0; i < 2; ++i) {
        value |= static_cast<std::uint16_t>(
            memory_[static_cast<std::size_t>(address) + i]
        ) << (i * 8);
    }

    return true;
}

bool AddressSpace::Write16(
    std::uint64_t address,
    std::uint16_t value
) {
    if (address > memory_.size() ||
        memory_.size() - static_cast<std::size_t>(address) < 2)
        return false;

    for (int i = 0; i < 2; ++i) {
        memory_[static_cast<std::size_t>(address) + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }

    return true;
}

bool AddressSpace::Read32(
    std::uint64_t address,
    std::uint32_t& value
) const {
    if (address > memory_.size() ||
        memory_.size() - static_cast<std::size_t>(address) < 4)
        return false;

    value = 0;

    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(
            memory_[static_cast<std::size_t>(address) + i]
        ) << (i * 8);
    }

    return true;
}

bool AddressSpace::Write32(
    std::uint64_t address,
    std::uint32_t value
) {
    if (address > memory_.size() ||
        memory_.size() - static_cast<std::size_t>(address) < 4)
        return false;

    for (int i = 0; i < 4; ++i) {
        memory_[static_cast<std::size_t>(address) + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }

    return true;
}

bool AddressSpace::Read64(
    std::uint64_t address,
    std::uint64_t& value
) const {
    if (address > memory_.size() ||
        memory_.size() - static_cast<std::size_t>(address) < 8)
        return false;

    value = 0;

    for (int i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(
            memory_[static_cast<std::size_t>(address) + i]
        ) << (i * 8);
    }

    return true;
}

bool AddressSpace::Write64(
    std::uint64_t address,
    std::uint64_t value
) {
    if (address > memory_.size() ||
        memory_.size() - static_cast<std::size_t>(address) < 8)
        return false;

    for (int i = 0; i < 8; ++i) {
        memory_[static_cast<std::size_t>(address) + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }

    return true;
}

bool AddressSpace::ReadBlock(
    std::uint64_t address,
    std::uint8_t* destination,
    std::size_t size
) const {
    if (size == 0 || destination == nullptr ||
        address > memory_.size())
        return false;

    const auto offset = static_cast<std::size_t>(address);

    if (size > memory_.size() - offset)
        return false;

    std::copy_n(
        memory_.begin() + offset,
        size,
        destination
    );

    return true;
}

bool AddressSpace::WriteBlock(
    std::uint64_t address,
    const std::uint8_t* source,
    std::size_t size
) {
    if (size == 0 || source == nullptr ||
        address > memory_.size())
        return false;

    const auto offset = static_cast<std::size_t>(address);

    if (size > memory_.size() - offset)
        return false;

    std::copy_n(
        source,
        size,
        memory_.begin() + offset
    );

    return true;
}

}
