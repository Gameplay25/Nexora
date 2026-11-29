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
        const NcaSection& section
    );

    void Close();

    bool IsOpen() const;
    std::uint64_t Size() const;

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
    std::uint64_t size_ = 0;
};

}
