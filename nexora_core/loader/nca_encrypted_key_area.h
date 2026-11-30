#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t NcaEncryptedKeyAreaOffset = 0x300;
constexpr std::size_t NcaEncryptedKeyAreaSize = 0x40;
constexpr std::size_t NcaEncryptedKeyAreaEnd =
    NcaEncryptedKeyAreaOffset + NcaEncryptedKeyAreaSize;

using NcaEncryptedKeyAreaBuffer =
    std::array<std::uint8_t, NcaEncryptedKeyAreaSize>;

struct NcaEncryptedKeyAreaInfo {
    NcaEncryptedKeyAreaBuffer bytes{};
    bool all_zero = true;
};

struct NcaEncryptedKeyAreaResult {
    bool success = false;
    NcaEncryptedKeyAreaInfo info;
    std::string error;
};

NcaEncryptedKeyAreaResult ParseNcaEncryptedKeyArea(
    const std::uint8_t* header,
    std::size_t available_size
);

}
