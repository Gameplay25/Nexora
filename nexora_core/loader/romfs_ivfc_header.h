#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t RomFsIvfcHeaderSize = 0xE0;
constexpr std::size_t RomFsIvfcMaxLevels = 6;
constexpr std::size_t RomFsIvfcHashSize = 0x20;

struct RomFsIvfcLevel {
    std::uint64_t logical_offset = 0;
    std::uint64_t hash_data_size = 0;
    std::uint32_t block_size_log2 = 0;
    std::uint32_t reserved = 0;
};

struct RomFsIvfcHeaderResult {
    bool valid = false;
    std::string error;

    std::uint32_t id = 0;
    std::uint32_t master_hash_size = 0;
    std::uint32_t num_levels = 0;

    std::array<RomFsIvfcLevel, RomFsIvfcMaxLevels> levels{};

    std::array<std::uint8_t, RomFsIvfcHashSize> salt{};
    std::array<std::uint8_t, RomFsIvfcHashSize> master_hash{};
};

RomFsIvfcHeaderResult ParseRomFsIvfcHeader(
    const std::uint8_t* data,
    std::size_t available_size
);

}
