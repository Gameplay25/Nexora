#pragma once

#include "loader/nca_section_reader.h"
#include "loader/romfs_entry.h"
#include "loader/romfs_header.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Nexora::Loader {

class RomFsFileReader {
public:
    RomFsFileReader() = default;

    RomFsFileReader(const RomFsFileReader&) = delete;
    RomFsFileReader& operator=(const RomFsFileReader&) = delete;

    bool Open(
        NcaSectionReader& section,
        std::uint64_t level_offset,
        std::uint64_t level_size,
        const RomFsHeaderInfo& header,
        const RomFsFileEntry& entry
    );

    void Close();
    bool IsOpen() const;
    std::uint64_t Size() const;

    bool Read(
        std::uint64_t offset,
        std::uint8_t* destination,
        std::size_t length
    );

    bool Read(
        std::uint64_t offset,
        std::size_t length,
        std::vector<std::uint8_t>& output
    );

private:
    NcaSectionReader* section_ = nullptr;
    std::uint64_t data_section_offset_ = 0;
    std::uint64_t size_ = 0;
};

}
