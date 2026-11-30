#include "nca_key_area_decryptor.h"

#include <algorithm>

#include <openssl/crypto.h>

namespace Nexora::Loader {
namespace {

bool IsAreaEmpty(const NcaEncryptedKeyAreaInfo& area) {
    return std::all_of(
        area.bytes.begin(),
        area.bytes.end(),
        [](std::uint8_t value) {
            return value == 0;
        }
    );
}

void ClearKeys(
    std::array<NcaAes128Key, NcaKeyAreaBlockCount>& keys
) {
    for (auto& key : keys) {
        OPENSSL_cleanse(key.data(), key.size());
    }
}

} // namespace

NcaKeyAreaDecryptionResult DecryptNcaKeyArea(
    const NcaEncryptedKeyAreaInfo& encrypted_area,
    const NcaAes128Key& key_area_key
) {
    NcaKeyAreaDecryptionResult result;

    if (IsAreaEmpty(encrypted_area)) {
        result.error = "El area cifrada NCA esta completamente vacia";
        return result;
    }

    for (std::size_t i = 0; i < NcaKeyAreaBlockCount; ++i) {
        NcaAes128Key encrypted_block{};

        const std::size_t offset = i * encrypted_block.size();

        std::copy_n(
            encrypted_area.bytes.begin() + offset,
            encrypted_block.size(),
            encrypted_block.begin()
        );

        const bool decrypted = Aes128EcbDecryptBlock(
            key_area_key,
            encrypted_block,
            result.keys[i]
        );

        OPENSSL_cleanse(
            encrypted_block.data(),
            encrypted_block.size()
        );

        if (!decrypted) {
            ClearKeys(result.keys);
            result.error = "Fallo al descifrar un bloque del area NCA";
            return result;
        }
    }

    result.success = true;
    return result;
}

} // namespace Nexora::Loader
