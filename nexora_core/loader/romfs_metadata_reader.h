#pragma once

#include "loader/nca_section_reader.h"
#include "loader/romfs_entry.h"
#include "loader/romfs_header.h"

#include <cstdint>

namespace Nexora::Loader {

constexpr std::uint32_t RomFsMaxEntryNameSize = 0x1000;

class RomFsMetadataReader {
public:
    RomFsMetadataReader() = default;

    RomFsMetadataReader(const RomFsMetadataReader&) = delete;
    RomFsMetadataReader& operator=(const RomFsMetadataReader&) = delete;

    bool Open(
        NcaSectionReader& section,
        std::uint64_t level_offset,
        std::uint64_t level_size,
        const RomFsHeaderInfo& header
    );

    void Close();

    bool IsOpen() const;

    RomFsDirectoryEntryResult ReadDirectoryEntry(
        std::uint64_t entry_offset
    ) const;

    RomFsFileEntryResult ReadFileEntry(
        std::uint64_t entry_offset
    ) const;

private:
    NcaSectionReader* section_ = nullptr;

    std::uint64_t level_offset_ = 0;
    std::uint64_t level_size_ = 0;

    RomFsHeaderInfo header_;
};

}
