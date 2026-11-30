#pragma once

#include "loader/nca_section_reader.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace Nexora::Loader {

constexpr std::size_t AesCtrKeySize = 16;
constexpr std::size_t AesCtrCounterSize = 16;

class AesCtrReader {
public:
    AesCtrReader() = default;
    ~AesCtrReader();

    AesCtrReader(const AesCtrReader&) = delete;
    AesCtrReader& operator=(const AesCtrReader&) = delete;

    bool Open(
        NcaSectionReader& section,
        std::uint64_t section_offset,
        std::uint64_t section_size,
        const std::array<std::uint8_t, AesCtrKeySize>& key,
        const std::array<std::uint8_t, AesCtrCounterSize>& counter
    );

    void Close();
    bool IsOpen() const;

    std::uint64_t Size() const;

    bool Read(
        std::uint64_t offset,
        std::uint8_t* destination,
        std::size_t length
    ) const;

private:
    static bool AddCounterBlocks(
        std::array<std::uint8_t, AesCtrCounterSize>& counter,
        std::uint64_t blocks
    );

    NcaSectionReader* section_ = nullptr;

    std::uint64_t section_offset_ = 0;
    std::uint64_t size_ = 0;

    std::array<std::uint8_t, AesCtrKeySize> key_{};
    std::array<std::uint8_t, AesCtrCounterSize> counter_{};
};

}
