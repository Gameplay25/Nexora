#pragma once

#include "file_reader.h"
#include "nca_parser.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Nexora::Loader {

class NcaSectionReader {
public:
    NcaSectionReader() = default;

    bool Open(
        FileReader& reader,
        std::uint64_t nca_offset,
        std::uint64_t nca_size,
        const NcaSection& section,
        std::uint8_t section_index = 0xFF);

    void Close();

    bool IsOpen() const;
    std::uint64_t Size() const;
    std::uint8_t SectionIndex() const;
    std::uint64_t NcaOffsetInNca() const;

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
    FileReader* reader_ = nullptr;
    std::uint64_t absolute_offset_ = 0;
    std::uint64_t nca_offset_in_nca_ = 0;
    std::uint64_t size_ = 0;
    std::uint8_t section_index_ = 0xFF;
};

}
