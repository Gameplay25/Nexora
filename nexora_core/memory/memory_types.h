#pragma once

#include <cstdint>

namespace Nexora::Memory {

enum class RegionType : std::uint8_t {
    Unknown = 0,
    MainRam,
    SystemRam,
    DeviceMemory
};

enum class MemoryPermission : std::uint8_t {
    None = 0,
    Read = 1,
    Write = 2,
    Execute = 4
};

constexpr MemoryPermission operator|(
    MemoryPermission a,
    MemoryPermission b
) {
    return static_cast<MemoryPermission>(
        static_cast<std::uint8_t>(a) |
        static_cast<std::uint8_t>(b)
    );
}

constexpr bool HasPermission(
    MemoryPermission permissions,
    MemoryPermission requested
) {
    return (
        static_cast<std::uint8_t>(permissions) &
        static_cast<std::uint8_t>(requested)
    ) == static_cast<std::uint8_t>(requested);
}

}
