#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t NcaIntegrityMetaInfoSize = 0xF8;
constexpr std::size_t NcaIntegrityMetaMaxLayers = 6;
constexpr std::size_t NcaIntegrityMetaHashSize = 0x20;
constexpr std::size_t NcaIntegrityMetaSaltSize = 0x20;

struct NcaIntegrityMetaLevel {
    std::uint64_t logical_offset = 0;
    std::uint64_t hash_data_size = 0;
    std::uint32_t block_size_log2 = 0;
    std::uint32_t reserved = 0;
};

struct NcaIntegrityMetaInfoResult {
    bool valid = false;
    std::string error;

    std::uint32_t version = 0;
    std::uint32_t master_hash_size = 0;
    std::uint32_t max_layers = 0;

    std::array<NcaIntegrityMetaLevel, NcaIntegrityMetaMaxLayers> levels{};

    std::array<std::uint8_t, NcaIntegrityMetaSaltSize> signature_salt{};
    std::array<std::uint8_t, NcaIntegrityMetaHashSize> master_hash{};
    std::array<std::uint8_t, 0x18> reserved{};
};

NcaIntegrityMetaInfoResult ParseNcaIntegrityMetaInfo(
    const std::uint8_t* data,
    std::size_t available_size
);

}
