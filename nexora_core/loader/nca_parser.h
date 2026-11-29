#pragma once

#include "file_reader.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t NcaMetadataSize = 0x280;
constexpr std::uint64_t NcaFullHeaderSize = 0xC00;

using NcaMetadataBuffer =
    std::array<std::uint8_t, NcaMetadataSize>;

struct NcaSection {
    std::uint32_t media_start_offset = 0;
    std::uint32_t media_end_offset = 0;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
    bool present = false;
};

struct NcaInfo {
    std::string magic;

    std::uint8_t distribution_type = 0;
    std::uint8_t content_type = 0;
    std::uint8_t key_generation_old = 0;
    std::uint8_t key_area_encryption_key_index = 0;

    std::uint64_t declared_size = 0;
    std::uint64_t title_id = 0;

    std::uint32_t content_index = 0;
    std::uint32_t sdk_addon_version = 0;

    std::uint8_t key_generation = 0;
    std::uint8_t signature_key_generation = 0;

    std::array<std::uint8_t, 16> rights_id{};

    std::array<NcaSection, 4> sections{};
};

struct NcaResult {
    bool valid = false;
    std::string error;
    NcaInfo info;
};

NcaResult ParseNcaHeader(
    const NcaMetadataBuffer& header,
    std::uint64_t available_size
);

NcaResult ParseNca(
    FileReader& reader,
    std::uint64_t offset,
    std::uint64_t size
);

}
