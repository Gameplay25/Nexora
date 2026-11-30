#pragma once

#include "aes128_ecb.h"
#include "nca_encrypted_key_area.h"

#include <array>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t NcaKeyAreaBlockCount = 4;

struct NcaKeyAreaDecryptionResult {
    bool success = false;
    std::array<NcaAes128Key, NcaKeyAreaBlockCount> keys{};
    std::string error;
};

NcaKeyAreaDecryptionResult DecryptNcaKeyArea(
    const NcaEncryptedKeyAreaInfo& encrypted_area,
    const NcaAes128Key& key_area_key
);

}
