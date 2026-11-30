#include "loader/romfs_filesystem.h"

#include <limits>
#include <new>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace Nexora::Loader {

bool RomFsFilesystem::NormalizePath(
    const std::string& input,
    std::size_t maximum_length,
    std::string& output
) {
    output.clear();

    if (input.size() > maximum_length)
        return false;

    if (input.find('\\') != std::string::npos ||
        input.find('\0') != std::string::npos) {
        return false;
    }

    std::size_t position = 0;

    if (input.compare(0, 6, "romfs:") == 0) {
        if (input.size() < 7 || input[6] != '/')
            return false;

        position = 7;

        if (position < input.size() && input[position] == '/')
            return false;
    } else if (!input.empty() && input[0] == '/') {
        position = 1;

        if (position < input.size() && input[position] == '/')
            return false;
    }

    std::size_t end_input = input.size();

    // Acepta una barra final para directorios.
    if (end_input > position && input[end_input - 1] == '/')
        --end_input;

    while (position < end_input) {
        const std::size_t separator =
            input.find('/', position);

        const std::size_t segment_end =
            separator == std::string::npos ||
            separator >= end_input
                ? end_input
                : separator;

        const std::size_t segment_size =
            segment_end - position;

        if (segment_size == 0)
            return false;

        const std::string segment =
            input.substr(position, segment_size);

        if (segment == "." || segment == "..")
            return false;

        if (!output.empty()) {
            if (output.size() >= maximum_length)
                return false;

            output.push_back('/');
        }

        if (segment_size > maximum_length - output.size())
            return false;

        output += segment;

        position = segment_end + 1;
    }

    return output.size() <= maximum_length;
}

RomFsFilesystemResult RomFsFilesystem::Open(
    NcaSectionReader& section,
    std::uint64_t level_offset,
    std::uint64_t level_size,
    const RomFsHeaderInfo& header,
    const RomFsFilesystemLimits& limits
) {
    Close();

    RomFsFilesystemResult result;

    if (!section.IsOpen()) {
        result.error = "RomFS section is not open";
        return result;
    }

    if (limits.max_entries == 0 ||
        limits.max_depth == 0 ||
        limits.max_path_length == 0 ||
        limits.max_index_bytes == 0) {
        result.error = "RomFS filesystem limits cannot be zero";
        return result;
    }

    if (level_offset > section.Size() ||
        level_size > section.Size() - level_offset) {
        result.error = "RomFS level exceeds section bounds";
        return result;
    }

    if (!metadata_.Open(
            section,
            level_offset,
            level_size,
            header)) {
        result.error = "Failed to open RomFS metadata reader";
        return result;
    }

    if (!tree_.Open(metadata_)) {
        metadata_.Close();
        result.error = "Failed to open RomFS tree reader";
        return result;
    }

    try {
        std::unordered_map<std::uint32_t, std::string>
            directory_paths;

        std::uint64_t estimated_bytes = 0;

        auto add_budget = [&](std::size_t path_size,
                              bool temporary_directory) -> bool {
            // Conservative accounting for the index entry,
            // its path storage and hash-table overhead.
            const std::uint64_t copies =
                temporary_directory ? 2 : 1;

            const std::uint64_t path_bytes =
                static_cast<std::uint64_t>(path_size);

            if (path_bytes >
                (std::numeric_limits<std::uint64_t>::max() -
                 sizeof(Node) - 96) / copies) {
                return false;
            }

            const std::uint64_t cost =
                path_bytes * copies + sizeof(Node) + 96;

            if (estimated_bytes > limits.max_index_bytes ||
                cost > limits.max_index_bytes - estimated_bytes) {
                return false;
            }

            estimated_bytes += cost;
            return true;
        };

        auto valid_name = [](const std::string& name) {
            return !name.empty() &&
                name != "." &&
                name != ".." &&
                name.find('/') == std::string::npos;
        };

        RomFsTreeCallbacks callbacks;

        callbacks.on_directory =
            [&](std::uint32_t offset,
                std::uint32_t parent,
                const RomFsDirectoryEntry& entry) -> bool {

            std::string path;

            if (parent == RomFsInvalidEntry) {
                if (offset != 0 || !entry.name.empty()) {
                    result.error = "Invalid RomFS root directory";
                    return false;
                }
            } else {
                const auto parent_path =
                    directory_paths.find(parent);

                if (parent_path == directory_paths.end()) {
                    result.error = "Directory parent path is missing";
                    return false;
                }

                if (!valid_name(entry.name)) {
                    result.error = "Invalid directory name";
                    return false;
                }

                path = parent_path->second;

                if (!path.empty())
                    path.push_back('/');

                if (entry.name.size() >
                    limits.max_path_length - path.size()) {
                    result.error = "Directory path exceeds configured limit";
                    return false;
                }

                path += entry.name;
            }

            if (path.size() > limits.max_path_length) {
                result.error = "Directory path exceeds configured limit";
                return false;
            }

            if (!add_budget(path.size(), true)) {
                result.error = "RomFS index memory budget exceeded";
                return false;
            }

            Node node;
            node.directory = true;

            if (!index_.emplace(path, node).second) {
                result.error = "Duplicate RomFS path detected";
                return false;
            }

            if (!directory_paths.emplace(offset, path).second) {
                result.error = "Duplicate directory offset detected";
                return false;
            }

            return true;
        };

        callbacks.on_file =
            [&](std::uint32_t,
                std::uint32_t parent,
                const RomFsFileEntry& entry) -> bool {

            const auto parent_path =
                directory_paths.find(parent);

            if (parent_path == directory_paths.end()) {
                result.error = "File parent path is missing";
                return false;
            }

            if (!valid_name(entry.name)) {
                result.error = "Invalid file name";
                return false;
            }

            std::string path = parent_path->second;

            if (!path.empty())
                path.push_back('/');

            if (entry.name.size() >
                limits.max_path_length - path.size()) {
                result.error = "File path exceeds configured limit";
                return false;
            }

            path += entry.name;

            if (path.size() > limits.max_path_length) {
                result.error = "File path exceeds configured limit";
                return false;
            }

            if (!add_budget(path.size(), false)) {
                result.error = "RomFS index memory budget exceeded";
                return false;
            }

            Node node;
            node.directory = false;
            node.data_offset = entry.data_offset;
            node.data_size = entry.data_size;

            if (!index_.emplace(path, node).second) {
                result.error = "Duplicate RomFS path detected";
                return false;
            }

            return true;
        };

        RomFsTreeLimits tree_limits;
        tree_limits.max_entries = limits.max_entries;
        tree_limits.max_depth = limits.max_depth;

        const RomFsTreeResult traversal =
            tree_.Walk(callbacks, tree_limits, 0);

        if (!traversal.valid) {
            if (result.error.empty())
                result.error = traversal.error;

            Close();
            return result;
        }

        result.directory_count = traversal.directory_count;
        result.file_count = traversal.file_count;
        result.index_bytes = estimated_bytes;

        section_ = &section;
        level_offset_ = level_offset;
        level_size_ = level_size;
        header_ = header;

        result.success = true;
        return result;

    } catch (const std::bad_alloc&) {
        result.error = "Memory allocation failed while building RomFS index";
    } catch (const std::length_error&) {
        result.error = "RomFS index exceeded container limits";
    }

    Close();
    return result;
}

void RomFsFilesystem::Close() {
    tree_.Close();
    metadata_.Close();

    index_.clear();

    section_ = nullptr;
    level_offset_ = 0;
    level_size_ = 0;
    header_ = {};
}

bool RomFsFilesystem::IsOpen() const {
    return section_ != nullptr &&
        section_->IsOpen() &&
        !index_.empty();
}

bool RomFsFilesystem::Exists(const std::string& path) const {
    if (!IsOpen())
        return false;

    std::string normalized;

    if (!NormalizePath(path, 4096, normalized))
        return false;

    return index_.find(normalized) != index_.end();
}

bool RomFsFilesystem::IsDirectory(
    const std::string& path
) const {
    if (!IsOpen())
        return false;

    std::string normalized;

    if (!NormalizePath(path, 4096, normalized))
        return false;

    const auto it = index_.find(normalized);

    return it != index_.end() && it->second.directory;
}

std::uint64_t RomFsFilesystem::FileSize(
    const std::string& path
) const {
    if (!IsOpen())
        return 0;

    std::string normalized;

    if (!NormalizePath(path, 4096, normalized))
        return 0;

    const auto it = index_.find(normalized);

    if (it == index_.end() || it->second.directory)
        return 0;

    return it->second.data_size;
}

bool RomFsFilesystem::OpenFile(
    const std::string& path,
    RomFsFileReader& reader
) const {
    reader.Close();

    if (!IsOpen())
        return false;

    std::string normalized;

    if (!NormalizePath(path, 4096, normalized))
        return false;

    const auto it = index_.find(normalized);

    if (it == index_.end() || it->second.directory)
        return false;

    RomFsFileEntry entry;
    entry.data_offset = it->second.data_offset;
    entry.data_size = it->second.data_size;

    const std::size_t separator = normalized.find_last_of('/');

    entry.name = separator == std::string::npos
        ? normalized
        : normalized.substr(separator + 1);

    return reader.Open(
        *section_,
        level_offset_,
        level_size_,
        header_,
        entry
    );
}

}
