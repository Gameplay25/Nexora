#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t RomFsHeaderSize = 0x50;

struct RomFsHeaderInfo {
    std::uint64_t header_size = 0;

    std::uint64_t dir_hash_table_offset = 0;
    std::uint64_t dir_hash_table_size = 0;

    std::uint64_t dir_meta_table_offset = 0;
    std::uint64_t dir_meta_table_size = 0;

    std::uint64_t file_hash_table_offset = 0;
    std::uint64_t file_hash_table_size = 0;

    std::uint64_t file_meta_table_offset = 0;
    std::uint64_t file_meta_table_size = 0;

    std::uint64_t data_offset = 0;
};

struct RomFsHeaderResult {
    bool valid = false;
    std::string error;
    RomFsHeaderInfo info;
};

RomFsHeaderResult ParseRomFsHeader(
    const std::uint8_t* data,
    std::size_t available_size,
    std::uint64_t level_size
);

}
