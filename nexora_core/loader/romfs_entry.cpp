#include "loader/romfs_entry.h"

#include <limits>

namespace Nexora::Loader {
namespace {

std::uint32_t ReadU32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) |
        (static_cast<std::uint32_t>(p[1]) << 8) |
        (static_cast<std::uint32_t>(p[2]) << 16) |
        (static_cast<std::uint32_t>(p[3]) << 24);
}

std::uint64_t ReadU64(const std::uint8_t* p) {
    return static_cast<std::uint64_t>(ReadU32(p)) |
        (static_cast<std::uint64_t>(ReadU32(p + 4)) << 32);
}

bool IsValidUtf8(const std::uint8_t* data, std::size_t size) {
    std::size_t i = 0;

    while (i < size) {
        const std::uint8_t c = data[i];

        if (c == 0)
            return false;

        if (c <= 0x7F) {
            ++i;
            continue;
        }

        std::size_t count = 0;
        std::uint32_t codepoint = 0;

        if (c >= 0xC2 && c <= 0xDF) {
            count = 2;
            codepoint = c & 0x1F;
        } else if (c >= 0xE0 && c <= 0xEF) {
            count = 3;
            codepoint = c & 0x0F;
        } else if (c >= 0xF0 && c <= 0xF4) {
            count = 4;
            codepoint = c & 0x07;
        } else {
            return false;
        }

        if (count > size - i)
            return false;

        for (std::size_t j = 1; j < count; ++j) {
            const std::uint8_t next = data[i + j];

            if ((next & 0xC0) != 0x80)
                return false;

            codepoint = (codepoint << 6) | (next & 0x3F);
        }

        if ((count == 2 && codepoint < 0x80) ||
            (count == 3 && codepoint < 0x800) ||
            (count == 4 && codepoint < 0x10000) ||
            (codepoint >= 0xD800 && codepoint <= 0xDFFF) ||
            codepoint > 0x10FFFF) {
            return false;
        }

        i += count;
    }

    return true;
}

bool GetRecordSize(
    std::uint32_t name_size,
    std::size_t header_size,
    std::size_t available_size,
    std::size_t& record_size
) {
    const std::size_t name_length =
        static_cast<std::size_t>(name_size);

    if (name_length > available_size - header_size)
        return false;

    const std::size_t unaligned = header_size + name_length;

    if (unaligned > std::numeric_limits<std::size_t>::max() - 3)
        return false;

    record_size = (unaligned + 3) & ~std::size_t(3);

    return record_size <= available_size;
}

}

RomFsDirectoryEntryResult ParseRomFsDirectoryEntry(
    const std::uint8_t* data,
    std::size_t available_size
) {
    RomFsDirectoryEntryResult result;

    if (!data) {
        result.error = "Null directory entry data";
        return result;
    }

    if (available_size < RomFsDirectoryEntryHeaderSize) {
        result.error = "Truncated directory entry header";
        return result;
    }

    const std::uint32_t name_size = ReadU32(data + 0x14);

    if (!GetRecordSize(
            name_size,
            RomFsDirectoryEntryHeaderSize,
            available_size,
            result.record_size)) {
        result.error = "Directory entry name exceeds available data";
        return result;
    }

    const std::uint8_t* name =
        data + RomFsDirectoryEntryHeaderSize;

    if (!IsValidUtf8(name, name_size)) {
        result.error = "Invalid directory entry UTF-8 name";
        return result;
    }

    result.entry.parent = ReadU32(data);
    result.entry.sibling = ReadU32(data + 0x04);
    result.entry.child_directory = ReadU32(data + 0x08);
    result.entry.child_file = ReadU32(data + 0x0C);
    result.entry.next_hash = ReadU32(data + 0x10);
    result.entry.name.assign(
        reinterpret_cast<const char*>(name),
        name_size
    );

    result.valid = true;
    return result;
}

RomFsFileEntryResult ParseRomFsFileEntry(
    const std::uint8_t* data,
    std::size_t available_size
) {
    RomFsFileEntryResult result;

    if (!data) {
        result.error = "Null file entry data";
        return result;
    }

    if (available_size < RomFsFileEntryHeaderSize) {
        result.error = "Truncated file entry header";
        return result;
    }

    const std::uint32_t name_size = ReadU32(data + 0x1C);

    if (name_size == 0) {
        result.error = "File entry name is empty";
        return result;
    }

    if (!GetRecordSize(
            name_size,
            RomFsFileEntryHeaderSize,
            available_size,
            result.record_size)) {
        result.error = "File entry name exceeds available data";
        return result;
    }

    const std::uint8_t* name =
        data + RomFsFileEntryHeaderSize;

    if (!IsValidUtf8(name, name_size)) {
        result.error = "Invalid file entry UTF-8 name";
        return result;
    }

    result.entry.parent = ReadU32(data);
    result.entry.sibling = ReadU32(data + 0x04);
    result.entry.data_offset = ReadU64(data + 0x08);
    result.entry.data_size = ReadU64(data + 0x10);
    result.entry.next_hash = ReadU32(data + 0x18);
    result.entry.name.assign(
        reinterpret_cast<const char*>(name),
        name_size
    );

    result.valid = true;
    return result;
}

}
