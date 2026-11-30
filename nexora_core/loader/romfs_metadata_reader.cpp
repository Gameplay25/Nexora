#include "loader/romfs_metadata_reader.h"

#include <array>
#include <limits>
#include <vector>

namespace Nexora::Loader {
namespace {

struct Region {
    std::uint64_t offset;
    std::uint64_t size;
};

bool ValidRegion(
    const Region& region,
    std::uint64_t level_size,
    std::uint64_t header_size
) {
    if (region.offset > level_size)
        return false;

    if (region.size == 0)
        return true;

    if (region.offset < header_size)
        return false;

    return region.size <= level_size - region.offset;
}

bool RegionsOverlap(const Region& a, const Region& b) {
    if (a.size == 0 || b.size == 0)
        return false;

    return a.offset < b.offset + b.size &&
           b.offset < a.offset + a.size;
}

bool ValidReference(
    std::uint32_t reference,
    std::uint64_t table_size
) {
    return reference == RomFsInvalidEntry ||
        (reference < table_size && (reference & 3U) == 0);
}

std::uint32_t ReadU32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) |
        (static_cast<std::uint32_t>(p[1]) << 8) |
        (static_cast<std::uint32_t>(p[2]) << 16) |
        (static_cast<std::uint32_t>(p[3]) << 24);
}

bool ReadRecord(
    NcaSectionReader& section,
    std::uint64_t level_offset,
    std::uint64_t table_offset,
    std::uint64_t table_size,
    std::uint64_t entry_offset,
    std::size_t fixed_header_size,
    std::size_t name_length_offset,
    std::vector<std::uint8_t>& record,
    std::string& error
) {
    if ((entry_offset & 3U) != 0) {
        error = "Entry offset is not 4-byte aligned";
        return false;
    }

    if (entry_offset > table_size ||
        fixed_header_size > table_size - entry_offset) {
        error = "Entry header outside metadata table";
        return false;
    }

    std::array<std::uint8_t, RomFsFileEntryHeaderSize> fixed{};

    if (!section.Read(
            level_offset + table_offset + entry_offset,
            fixed.data(),
            fixed_header_size)) {
        error = "Failed to read entry header";
        return false;
    }

    const std::uint32_t name_size =
        ReadU32(fixed.data() + name_length_offset);

    if (name_size > RomFsMaxEntryNameSize) {
        error = "Entry name exceeds configured safety limit";
        return false;
    }

    const std::uint64_t unaligned =
        fixed_header_size + static_cast<std::uint64_t>(name_size);

    const std::uint64_t record_size =
        (unaligned + 3U) & ~std::uint64_t(3U);

    if (record_size > table_size - entry_offset) {
        error = "Complete entry exceeds metadata table";
        return false;
    }

    record.resize(static_cast<std::size_t>(record_size));

    if (!section.Read(
            level_offset + table_offset + entry_offset,
            record.data(),
            record.size())) {
        record.clear();
        error = "Failed to read complete entry";
        return false;
    }

    return true;
}

}

bool RomFsMetadataReader::Open(
    NcaSectionReader& section,
    std::uint64_t level_offset,
    std::uint64_t level_size,
    const RomFsHeaderInfo& header
) {
    Close();

    if (!section.IsOpen() || level_size < RomFsHeaderSize)
        return false;

    if (level_offset > section.Size() ||
        level_size > section.Size() - level_offset) {
        return false;
    }

    if (header.header_size != RomFsHeaderSize ||
        header.data_offset < RomFsHeaderSize ||
        header.data_offset > level_size) {
        return false;
    }

    const Region regions[] = {
        {header.dir_hash_table_offset,
         header.dir_hash_table_size},
        {header.dir_meta_table_offset,
         header.dir_meta_table_size},
        {header.file_hash_table_offset,
         header.file_hash_table_size},
        {header.file_meta_table_offset,
         header.file_meta_table_size}
    };

    std::uint64_t maximum_table_end = RomFsHeaderSize;

    for (const auto& region : regions) {
        if (!ValidRegion(region, level_size, header.header_size))
            return false;

        if (region.size > 0) {
            const std::uint64_t end = region.offset + region.size;

            if (end > maximum_table_end)
                maximum_table_end = end;
        }
    }

    for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = i + 1; j < 4; ++j) {
            if (RegionsOverlap(regions[i], regions[j]))
                return false;
        }
    }

    if (header.data_offset < maximum_table_end)
        return false;

    section_ = &section;
    level_offset_ = level_offset;
    level_size_ = level_size;
    header_ = header;

    return true;
}

void RomFsMetadataReader::Close() {
    section_ = nullptr;
    level_offset_ = 0;
    level_size_ = 0;
    header_ = {};
}

bool RomFsMetadataReader::IsOpen() const {
    return section_ != nullptr &&
        section_->IsOpen() &&
        level_offset_ <= section_->Size() &&
        level_size_ <= section_->Size() - level_offset_;
}

RomFsDirectoryEntryResult RomFsMetadataReader::ReadDirectoryEntry(
    std::uint64_t entry_offset
) const {
    RomFsDirectoryEntryResult result;

    if (!IsOpen()) {
        result.error = "RomFS metadata reader is not open";
        return result;
    }

    std::vector<std::uint8_t> record;

    if (!ReadRecord(
            *section_,
            level_offset_,
            header_.dir_meta_table_offset,
            header_.dir_meta_table_size,
            entry_offset,
            RomFsDirectoryEntryHeaderSize,
            0x14,
            record,
            result.error)) {
        return result;
    }

    result = ParseRomFsDirectoryEntry(record.data(), record.size());

    if (!result.valid)
        return result;

    const auto& entry = result.entry;

    if (!ValidReference(entry.parent, header_.dir_meta_table_size) ||
        !ValidReference(entry.sibling, header_.dir_meta_table_size) ||
        !ValidReference(
            entry.child_directory,
            header_.dir_meta_table_size
        ) ||
        !ValidReference(entry.child_file, header_.file_meta_table_size) ||
        !ValidReference(entry.next_hash, header_.dir_meta_table_size)) {
        result.valid = false;
        result.error = "Directory entry contains an invalid metadata reference";
    }

    return result;
}

RomFsFileEntryResult RomFsMetadataReader::ReadFileEntry(
    std::uint64_t entry_offset
) const {
    RomFsFileEntryResult result;

    if (!IsOpen()) {
        result.error = "RomFS metadata reader is not open";
        return result;
    }

    std::vector<std::uint8_t> record;

    if (!ReadRecord(
            *section_,
            level_offset_,
            header_.file_meta_table_offset,
            header_.file_meta_table_size,
            entry_offset,
            RomFsFileEntryHeaderSize,
            0x1C,
            record,
            result.error)) {
        return result;
    }

    result = ParseRomFsFileEntry(record.data(), record.size());

    if (!result.valid)
        return result;

    const auto& entry = result.entry;

    if (!ValidReference(entry.parent, header_.dir_meta_table_size) ||
        !ValidReference(entry.sibling, header_.file_meta_table_size) ||
        !ValidReference(entry.next_hash, header_.file_meta_table_size)) {
        result.valid = false;
        result.error = "File entry contains an invalid metadata reference";
        return result;
    }

    const std::uint64_t data_region_size =
        level_size_ - header_.data_offset;

    if (entry.data_offset > data_region_size ||
        entry.data_size > data_region_size - entry.data_offset) {
        result.valid = false;
        result.error = "File data range exceeds RomFS data region";
    }

    return result;
}

}
