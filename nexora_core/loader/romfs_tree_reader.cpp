#include "loader/romfs_tree_reader.h"

#include <algorithm>
#include <new>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Nexora::Loader {

bool RomFsTreeReader::Open(RomFsMetadataReader& metadata) {
    Close();

    if (!metadata.IsOpen())
        return false;

    metadata_ = &metadata;
    return true;
}

void RomFsTreeReader::Close() {
    metadata_ = nullptr;
}

bool RomFsTreeReader::IsOpen() const {
    return metadata_ != nullptr && metadata_->IsOpen();
}

RomFsTreeResult RomFsTreeReader::Walk(
    const RomFsTreeCallbacks& callbacks,
    const RomFsTreeLimits& limits,
    std::uint32_t root_offset
) const {
    RomFsTreeResult result;

    if (!IsOpen()) {
        result.error = "RomFS tree reader is not open";
        return result;
    }

    if (limits.max_entries == 0) {
        result.error = "Maximum entry count cannot be zero";
        return result;
    }

    if (limits.max_depth == 0) {
        result.error = "Maximum depth cannot be zero";
        return result;
    }

    struct PendingDirectory {
        std::uint32_t offset;
        std::uint32_t depth;
    };

    try {
        std::vector<PendingDirectory> pending;
        std::unordered_set<std::uint32_t> visited_directories;
        std::unordered_set<std::uint32_t> visited_files;

        pending.push_back({root_offset, 0});
        visited_directories.insert(root_offset);

        result.entry_count = 1;

        while (!pending.empty()) {
            const PendingDirectory current = pending.back();
            pending.pop_back();

            const auto directory =
                metadata_->ReadDirectoryEntry(current.offset);

            if (!directory.valid) {
                result.error =
                    "Invalid directory entry at offset " +
                    std::to_string(current.offset) + ": " +
                    directory.error;
                return result;
            }

            if (current.offset == root_offset) {
                if (directory.entry.parent != RomFsInvalidEntry) {
                    result.error = "Root directory has a parent";
                    return result;
                }
            }

            ++result.directory_count;

            if (callbacks.on_directory &&
                !callbacks.on_directory(
                    current.offset,
                    directory.entry.parent,
                    directory.entry
                )) {
                result.error = "Directory callback aborted traversal";
                return result;
            }

            // Enumerate files belonging to this directory.
            std::unordered_set<std::uint32_t> file_chain;
            std::uint32_t file_offset = directory.entry.child_file;

            while (file_offset != RomFsInvalidEntry) {
                if (!file_chain.insert(file_offset).second) {
                    result.error =
                        "Cycle detected in file sibling chain";
                    return result;
                }

                if (!visited_files.insert(file_offset).second) {
                    result.error =
                        "File entry referenced more than once";
                    return result;
                }

                if (result.entry_count >= limits.max_entries) {
                    result.error = "Maximum RomFS entry count exceeded";
                    return result;
                }

                const auto file =
                    metadata_->ReadFileEntry(file_offset);

                if (!file.valid) {
                    result.error =
                        "Invalid file entry at offset " +
                        std::to_string(file_offset) + ": " +
                        file.error;
                    return result;
                }

                if (file.entry.parent != current.offset) {
                    result.error =
                        "File parent does not match containing directory";
                    return result;
                }

                ++result.entry_count;
                ++result.file_count;

                if (callbacks.on_file &&
                    !callbacks.on_file(
                        file_offset,
                        current.offset,
                        file.entry
                    )) {
                    result.error = "File callback aborted traversal";
                    return result;
                }

                file_offset = file.entry.sibling;
            }

            // Enumerate child directories. They are queued for iterative
            // depth-first traversal, avoiding recursive call-stack growth.
            std::unordered_set<std::uint32_t> directory_chain;
            std::vector<PendingDirectory> children;

            std::uint32_t child_offset =
                directory.entry.child_directory;

            while (child_offset != RomFsInvalidEntry) {
                if (!directory_chain.insert(child_offset).second) {
                    result.error =
                        "Cycle detected in directory sibling chain";
                    return result;
                }

                if (visited_directories.find(child_offset) !=
                    visited_directories.end()) {
                    result.error =
                        "Directory entry referenced more than once";
                    return result;
                }

                if (result.entry_count >= limits.max_entries) {
                    result.error = "Maximum RomFS entry count exceeded";
                    return result;
                }

                const auto child =
                    metadata_->ReadDirectoryEntry(child_offset);

                if (!child.valid) {
                    result.error =
                        "Invalid child directory at offset " +
                        std::to_string(child_offset) + ": " +
                        child.error;
                    return result;
                }

                if (child.entry.parent != current.offset) {
                    result.error =
                        "Directory parent does not match containing directory";
                    return result;
                }

                const std::uint32_t child_depth = current.depth + 1;

                if (child_depth > limits.max_depth) {
                    result.error = "Maximum RomFS directory depth exceeded";
                    return result;
                }

                visited_directories.insert(child_offset);
                ++result.entry_count;

                children.push_back({child_offset, child_depth});
                child_offset = child.entry.sibling;
            }

            // Reverse insertion preserves the original sibling order
            // when the stack is consumed.
            for (auto it = children.rbegin(); it != children.rend(); ++it)
                pending.push_back(*it);
        }

        result.valid = true;
        return result;

    } catch (const std::bad_alloc&) {
        result.error = "Memory allocation failed during RomFS traversal";
    } catch (const std::length_error&) {
        result.error = "RomFS traversal container limit exceeded";
    }

    return result;
}

}
