#pragma once

#include "loader/romfs_file_reader.h"
#include "loader/romfs_metadata_reader.h"
#include "loader/romfs_tree_reader.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace Nexora::Loader {

struct RomFsFilesystemLimits {
    std::uint64_t max_entries = 65536;
    std::uint32_t max_depth = 1024;
    std::size_t max_path_length = 4096;
    std::uint64_t max_index_bytes = 8ULL * 1024 * 1024;
};

struct RomFsFilesystemResult {
    bool success = false;
    std::string error;

    std::uint64_t directory_count = 0;
    std::uint64_t file_count = 0;
    std::uint64_t index_bytes = 0;
};

class RomFsFilesystem {
public:
    RomFsFilesystem() = default;

    RomFsFilesystem(const RomFsFilesystem&) = delete;
    RomFsFilesystem& operator=(const RomFsFilesystem&) = delete;

    RomFsFilesystemResult Open(
        NcaSectionReader& section,
        std::uint64_t level_offset,
        std::uint64_t level_size,
        const RomFsHeaderInfo& header,
        const RomFsFilesystemLimits& limits = {}
    );

    void Close();
    bool IsOpen() const;

    bool Exists(const std::string& path) const;
    bool IsDirectory(const std::string& path) const;

    std::uint64_t FileSize(const std::string& path) const;

    bool OpenFile(
        const std::string& path,
        RomFsFileReader& reader
    ) const;

private:
    struct Node {
        bool directory = false;
        std::uint64_t data_offset = 0;
        std::uint64_t data_size = 0;
    };

    static bool NormalizePath(
        const std::string& input,
        std::size_t maximum_length,
        std::string& output
    );

    NcaSectionReader* section_ = nullptr;

    std::uint64_t level_offset_ = 0;
    std::uint64_t level_size_ = 0;

    RomFsHeaderInfo header_;

    RomFsMetadataReader metadata_;
    RomFsTreeReader tree_;

    std::unordered_map<std::string, Node> index_;
};

}
