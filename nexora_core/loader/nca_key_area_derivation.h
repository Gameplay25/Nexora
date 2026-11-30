#pragma once

#include "aes128_ecb.h"
#include "nca_key_area_context.h"

#include <cstdint>
#include <string>

namespace Nexora::Loader {

struct NcaKeyAreaKeyResult {
    bool success = false;
    NcaAes128Key key{};
    bool used_prederived_key = false;
    std::string error;
};

// master_key_generation is the hexadecimal suffix of master_key_##.
// Generation selection from NCA header fields is intentionally separate.
NcaKeyAreaKeyResult DeriveNcaKeyAreaKey(
    const KeyManager& keys,
    std::uint8_t master_key_generation,
    NcaKeyAreaCategory category
);

}
