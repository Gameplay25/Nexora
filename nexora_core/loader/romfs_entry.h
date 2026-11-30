#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::uint32_t RomFsInvalidEntry = 0xFFFFFFFFU;
constexpr std::size_t RomFsDirectoryEntryHeaderSize = 0x18;
constexpr std::size_t RomFsFileEntryHeaderSize = 0x20;

struct RomFsDirectoryEntry {
    std::uint32_t parent = RomFsInvalidEntry;
    std::uint32_t sibling = RomFsInvalidEntry;
    std::uint32_t child_directory = RomFsInvalidEntry;
    std::uint32_t child_file = RomFsInvalidEntry;
    std::uint32_t next_hash = RomFsInvalidEntry;
    std::string name;
};

struct RomFsFileEntry {
    std::uint32_t parent = RomFsInvalidEntry;
    std::uint32_t sibling = RomFsInvalidEntry;
    std::uint64_t data_offset = 0;
    std::uint64_t data_size = 0;
    std::uint32_t next_hash = RomFsInvalidEntry;
    std::string name;
};

template <typename T>
struct RomFsEntryResult {
    bool valid = false;
    std::string error;
    T entry;
    std::size_t record_size = 0;
};

using RomFsDirectoryEntryResult =
    RomFsEntryResult<RomFsDirectoryEntry>;

using RomFsFileEntryResult =
    RomFsEntryResult<RomFsFileEntry>;

RomFsDirectoryEntryResult ParseRomFsDirectoryEntry(
    const std::uint8_t* data,
    std::size_t available_size
);

RomFsFileEntryResult ParseRomFsFileEntry(
    const std::uint8_t* data,
    std::size_t available_size
);

}
