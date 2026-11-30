#pragma once

#include "loader/romfs_metadata_reader.h"

#include <cstdint>
#include <functional>
#include <string>

namespace Nexora::Loader {

struct RomFsTreeLimits {
    std::uint64_t max_entries = 65536;
    std::uint32_t max_depth = 1024;
};

struct RomFsTreeCallbacks {
    std::function<bool(
        std::uint32_t,
        std::uint32_t,
        const RomFsDirectoryEntry&
    )> on_directory;

    std::function<bool(
        std::uint32_t,
        std::uint32_t,
        const RomFsFileEntry&
    )> on_file;
};

struct RomFsTreeResult {
    bool valid = false;
    std::string error;

    std::uint64_t directory_count = 0;
    std::uint64_t file_count = 0;
    std::uint64_t entry_count = 0;
};

class RomFsTreeReader {
public:
    RomFsTreeReader() = default;

    RomFsTreeReader(const RomFsTreeReader&) = delete;
    RomFsTreeReader& operator=(const RomFsTreeReader&) = delete;

    bool Open(RomFsMetadataReader& metadata);
    void Close();
    bool IsOpen() const;

    RomFsTreeResult Walk(
        const RomFsTreeCallbacks& callbacks = {},
        const RomFsTreeLimits& limits = {},
        std::uint32_t root_offset = 0
    ) const;

private:
    RomFsMetadataReader* metadata_ = nullptr;
};

}
