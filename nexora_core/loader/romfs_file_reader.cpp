#include "loader/romfs_file_reader.h"

#include <new>
#include <stdexcept>

namespace Nexora::Loader {

bool RomFsFileReader::Open(
    NcaSectionReader& section,
    std::uint64_t level_offset,
    std::uint64_t level_size,
    const RomFsHeaderInfo& header,
    const RomFsFileEntry& entry
) {
    Close();

    if (!section.IsOpen())
        return false;

    const std::uint64_t section_size = section.Size();

    if (level_offset > section_size ||
        level_size > section_size - level_offset) {
        return false;
    }

    if (header.header_size != RomFsHeaderSize)
        return false;

    if (header.data_offset < RomFsHeaderSize ||
        header.data_offset > level_size) {
        return false;
    }

    const std::uint64_t data_region_size =
        level_size - header.data_offset;

    if (entry.data_offset > data_region_size)
        return false;

    if (entry.data_size >
        data_region_size - entry.data_offset) {
        return false;
    }

    // All additions are safe because the corresponding ranges
    // were checked against the section and level sizes above.
    const std::uint64_t file_offset =
        level_offset + header.data_offset + entry.data_offset;

    if (file_offset > section_size ||
        entry.data_size > section_size - file_offset) {
        return false;
    }

    section_ = &section;
    data_section_offset_ = file_offset;
    size_ = entry.data_size;

    return true;
}

void RomFsFileReader::Close() {
    section_ = nullptr;
    data_section_offset_ = 0;
    size_ = 0;
}

bool RomFsFileReader::IsOpen() const {
    return section_ != nullptr && section_->IsOpen();
}

std::uint64_t RomFsFileReader::Size() const {
    return IsOpen() ? size_ : 0;
}

bool RomFsFileReader::Read(
    std::uint64_t offset,
    std::uint8_t* destination,
    std::size_t length
) {
    if (!IsOpen())
        return false;

    if (length != 0 && destination == nullptr)
        return false;

    if (offset > size_ ||
        static_cast<std::uint64_t>(length) > size_ - offset) {
        return false;
    }

    if (length == 0)
        return true;

    return section_->Read(
        data_section_offset_ + offset,
        destination,
        length
    );
}

bool RomFsFileReader::Read(
    std::uint64_t offset,
    std::size_t length,
    std::vector<std::uint8_t>& output
) {
    output.clear();

    if (!IsOpen())
        return false;

    if (offset > size_ ||
        static_cast<std::uint64_t>(length) > size_ - offset) {
        return false;
    }

    try {
        output.resize(length);
    } catch (const std::bad_alloc&) {
        output.clear();
        return false;
    } catch (const std::length_error&) {
        output.clear();
        return false;
    }

    if (length == 0)
        return true;

    if (!Read(offset, output.data(), length)) {
        output.clear();
        return false;
    }

    return true;
}

}
