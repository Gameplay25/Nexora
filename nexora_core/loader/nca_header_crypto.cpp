#include "nca_header_crypto.h"

#include <array>
#include <cstring>
#include <memory>

#include <openssl/evp.h>

namespace Nexora::Loader {
namespace {

using EvpContext =
    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;

bool DecryptSector(
    NcaHeaderBuffer& buffer,
    std::size_t offset,
    std::uint64_t sector_index,
    const NcaHeaderKey& key
) {
    if (offset > buffer.size() ||
        NcaXtsSectorSize > buffer.size() - offset) {
        return false;
    }

    std::array<std::uint8_t, 16> tweak{};

    // Nintendo codifica el índice del sector en big-endian.
    for (std::size_t i = 0; i < sizeof(sector_index); ++i) {
        tweak[15 - i] = static_cast<std::uint8_t>(
            sector_index >> (i * 8)
        );
    }

    EvpContext context(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);

    if (!context) {
        return false;
    }

    if (EVP_DecryptInit_ex(
            context.get(),
            EVP_aes_128_xts(),
            nullptr,
            key.data(),
            tweak.data()) != 1) {
        return false;
    }

    if (EVP_CIPHER_CTX_set_padding(context.get(), 0) != 1) {
        return false;
    }

    std::array<
        std::uint8_t,
        NcaXtsSectorSize + EVP_MAX_BLOCK_LENGTH
    > output{};

    int update_size = 0;
    int final_size = 0;

    if (EVP_DecryptUpdate(
            context.get(),
            output.data(),
            &update_size,
            buffer.data() + offset,
            static_cast<int>(NcaXtsSectorSize)) != 1) {
        return false;
    }

    if (EVP_DecryptFinal_ex(
            context.get(),
            output.data() + update_size,
            &final_size) != 1) {
        return false;
    }

    if (update_size + final_size !=
        static_cast<int>(NcaXtsSectorSize)) {
        return false;
    }

    std::memcpy(
        buffer.data() + offset,
        output.data(),
        NcaXtsSectorSize
    );

    return true;
}

NcaHeaderVersion DetectVersion(const NcaHeaderBuffer& buffer) {
    const std::uint8_t* magic = buffer.data() + 0x200;

    if (std::memcmp(magic, "NCA2", 4) == 0) {
        return NcaHeaderVersion::NCA2;
    }

    if (std::memcmp(magic, "NCA3", 4) == 0) {
        return NcaHeaderVersion::NCA3;
    }

    return NcaHeaderVersion::Unknown;
}

} // namespace

NcaHeaderCryptoResult DecryptNcaHeader(
    NcaHeaderBuffer& header,
    const NcaHeaderKey& key
) {
    NcaHeaderBuffer decrypted = header;

    // Los dos primeros sectores utilizan los índices 0 y 1.
    for (std::size_t sector = 0; sector < 2; ++sector) {
        if (!DecryptSector(
                decrypted,
                sector * NcaXtsSectorSize,
                sector,
                key)) {
            return {};
        }
    }

    const NcaHeaderVersion version = DetectVersion(decrypted);

    if (version == NcaHeaderVersion::Unknown) {
        return {};
    }

    // NCA3 utiliza índices consecutivos.
    // NCA2 reutiliza el índice 0 para cada cabecera de sección.
    for (std::size_t sector = 2; sector < 6; ++sector) {
        const std::uint64_t tweak_index =
            version == NcaHeaderVersion::NCA3 ? sector : 0;

        if (!DecryptSector(
                decrypted,
                sector * NcaXtsSectorSize,
                tweak_index,
                key)) {
            return {};
        }
    }

    header = decrypted;

    return {true, version};
}

} // namespace Nexora::Loader
