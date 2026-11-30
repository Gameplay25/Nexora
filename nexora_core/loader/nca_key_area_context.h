#pragma once

#include "nca_encrypted_key_area.h"
#include "nca_parser.h"

#include <array>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

enum class NcaKeyAreaCategory : std::uint8_t {
    Application = 0,
    Ocean = 1,
    System = 2,
    Unknown = 0xFF
};

enum class NcaContentKeySource : std::uint8_t {
    KeyArea,
    RightsId
};

struct NcaKeyAreaContext {
    NcaKeyAreaCategory category = NcaKeyAreaCategory::Unknown;
    NcaContentKeySource content_key_source =
        NcaContentKeySource::KeyArea;

    std::uint8_t raw_key_area_encryption_key_index = 0;
    std::uint8_t key_generation_old = 0;
    std::uint8_t key_generation = 0;
    std::uint8_t signature_key_generation = 0;

    std::array<std::uint8_t, 16> rights_id{};
    bool has_rights_id = false;
    bool encrypted_key_area_all_zero = true;
};

struct NcaKeyAreaContextResult {
    bool success = false;
    NcaKeyAreaContext context;
    std::string error;
};

NcaKeyAreaContextResult ResolveNcaKeyAreaContext(
    const NcaInfo& nca,
    const NcaEncryptedKeyAreaInfo& encrypted_key_area
);

}
