#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Nexora::Loader {

constexpr std::size_t NcaEncryptedHeaderSize = 0xC00;
constexpr std::size_t NcaXtsSectorSize = 0x200;
constexpr std::size_t NcaHeaderKeySize = 32;

using NcaHeaderBuffer =
    std::array<std::uint8_t, NcaEncryptedHeaderSize>;

using NcaHeaderKey =
    std::array<std::uint8_t, NcaHeaderKeySize>;

enum class NcaHeaderVersion {
    Unknown,
    NCA2,
    NCA3
};

struct NcaHeaderCryptoResult {
    bool success = false;
    NcaHeaderVersion version = NcaHeaderVersion::Unknown;
};

NcaHeaderCryptoResult DecryptNcaHeader(
    NcaHeaderBuffer& header,
    const NcaHeaderKey& key
);

}
