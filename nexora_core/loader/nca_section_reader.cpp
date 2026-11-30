#include "nca_section_reader.h"

namespace Nexora::Loader {

bool NcaSectionReader::Open(
    FileReader& reader,
    std::uint64_t nca_offset,
    std::uint64_t nca_size,
    const NcaSection& section,
    std::uint8_t section_index) {
    Close();

    if (!reader.IsOpen() || !section.present || section.size == 0) {
        return false;
    }

    const std::uint64_t file_size = reader.Size();

    if (nca_offset > file_size ||
        nca_size > file_size - nca_offset) {
        return false;
    }

    if (section.offset > nca_size ||
        section.size > nca_size - section.offset) {
        return false;
    }

    absolute_offset_ = nca_offset + section.offset;
    nca_offset_in_nca_ = section.offset;
    size_ = section.size;
    section_index_ = section_index;
    reader_ = &reader;

    return true;
}

void NcaSectionReader::Close() {
    reader_ = nullptr;
    absolute_offset_ = 0;
    nca_offset_in_nca_ = 0;
    size_ = 0;
    section_index_ = 0xFF;
}

bool NcaSectionReader::IsOpen() const {
    return reader_ != nullptr && reader_->IsOpen();
}

std::uint64_t NcaSectionReader::Size() const {
    return IsOpen() ? size_ : 0;
}

std::uint8_t NcaSectionReader::SectionIndex() const {
    return IsOpen() ? section_index_ : 0xFF;
}

std::uint64_t NcaSectionReader::NcaOffsetInNca() const {
    return IsOpen() ? nca_offset_in_nca_ : 0;
}

bool NcaSectionReader::Read(
    std::uint64_t offset,
    std::uint8_t* destination,
    std::size_t length
) {
    if (!IsOpen()) {
        return false;
    }

    if (offset > size_ ||
        static_cast<std::uint64_t>(length) > size_ - offset) {
        return false;
    }

    if (length == 0) {
        return true;
    }

    if (destination == nullptr) {
        return false;
    }

    return reader_->Read(
        absolute_offset_ + offset,
        destination,
        length
    );
}

bool NcaSectionReader::Read(
    std::uint64_t offset,
    std::size_t length,
    std::vector<std::uint8_t>& output
) {
    output.clear();

    if (!IsOpen() ||
        offset > size_ ||
        static_cast<std::uint64_t>(length) > size_ - offset) {
        return false;
    }

    return reader_->Read(
        absolute_offset_ + offset,
        length,
        output
    );
}

}
