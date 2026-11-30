#include "romfs_header.h"

#include <array>
#include <limits>

namespace Nexora::Loader {
namespace {

struct TableRange {
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

std::uint64_t ReadU64Le(const std::uint8_t* data) {
    std::uint64_t value = 0;

    for (unsigned int i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(data[i]) << (i * 8);
    }

    return value;
}

bool ValidateTable(
    std::uint64_t offset,
    std::uint64_t size,
    std::uint64_t level_size
) {
    if (size == 0) {
        return offset <= level_size;
    }

    if (offset < RomFsHeaderSize ||
        offset > std::numeric_limits<std::uint64_t>::max() - size) {
        return false;
    }

    return offset + size <= level_size;
}

bool ValidateTableLayout(
    const std::array<TableRange, 4>& tables,
    std::uint64_t data_offset
) {
    std::uint64_t maximum_table_end = RomFsHeaderSize;

    for (std::size_t i = 0; i < tables.size(); ++i) {
        const auto& current = tables[i];

        if (current.size == 0) {
            continue;
        }

        const std::uint64_t current_end =
            current.offset + current.size;

        if (current_end > maximum_table_end) {
            maximum_table_end = current_end;
        }

        for (std::size_t j = i + 1; j < tables.size(); ++j) {
            const auto& other = tables[j];

            if (other.size == 0) {
                continue;
            }

            const std::uint64_t other_end =
                other.offset + other.size;

            const bool overlaps =
                current.offset < other_end &&
                other.offset < current_end;

            if (overlaps) {
                return false;
            }
        }
    }

    return data_offset >= maximum_table_end;
}

} // namespace

RomFsHeaderResult ParseRomFsHeader(
    const std::uint8_t* data,
    std::size_t available_size,
    std::uint64_t level_size
) {
    RomFsHeaderResult result;

    if (data == nullptr) {
        result.error = "RomFS header data is null";
        return result;
    }

    if (available_size < RomFsHeaderSize) {
        result.error = "RomFS header is smaller than 0x50 bytes";
        return result;
    }

    if (level_size < RomFsHeaderSize) {
        result.error = "RomFS data level is smaller than its header";
        return result;
    }

    auto& info = result.info;

    info.header_size = ReadU64Le(data + 0x00);

    info.dir_hash_table_offset = ReadU64Le(data + 0x08);
    info.dir_hash_table_size = ReadU64Le(data + 0x10);

    info.dir_meta_table_offset = ReadU64Le(data + 0x18);
    info.dir_meta_table_size = ReadU64Le(data + 0x20);

    info.file_hash_table_offset = ReadU64Le(data + 0x28);
    info.file_hash_table_size = ReadU64Le(data + 0x30);

    info.file_meta_table_offset = ReadU64Le(data + 0x38);
    info.file_meta_table_size = ReadU64Le(data + 0x40);

    info.data_offset = ReadU64Le(data + 0x48);

    if (info.header_size != RomFsHeaderSize) {
        result.error = "Invalid RomFS header size";
        return result;
    }

    const std::array<TableRange, 4> tables = {{
        {info.dir_hash_table_offset, info.dir_hash_table_size},
        {info.dir_meta_table_offset, info.dir_meta_table_size},
        {info.file_hash_table_offset, info.file_hash_table_size},
        {info.file_meta_table_offset, info.file_meta_table_size}
    }};

    for (const auto& table : tables) {
        if (!ValidateTable(table.offset, table.size, level_size)) {
            result.error = "RomFS table range is outside its data level";
            return result;
        }
    }

    if (!ValidateTableLayout(tables, info.data_offset)) {
        result.error =
            "RomFS tables overlap or data offset precedes table data";
        return result;
    }

    if (info.data_offset < RomFsHeaderSize ||
        info.data_offset > level_size) {
        result.error = "RomFS data offset is outside its data level";
        return result;
    }

    result.valid = true;
    return result;
}

}
