#include "loader/nca_header_crypto.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>

#include <openssl/evp.h>

using namespace Nexora::Loader;

namespace {

bool EncryptSector(
    NcaHeaderBuffer& buffer,
    std::size_t offset,
    std::uint64_t sector_index,
    const NcaHeaderKey& key
) {
    std::array<std::uint8_t, 16> tweak{};

    for (std::size_t i = 0; i < sizeof(sector_index); ++i) {
        tweak[15 - i] = static_cast<std::uint8_t>(
            sector_index >> (i * 8)
        );
    }

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

    if (!ctx) {
        return false;
    }

    bool success = false;
    std::array<std::uint8_t, NcaXtsSectorSize + EVP_MAX_BLOCK_LENGTH>
        output{};

    int update_size = 0;
    int final_size = 0;

    if (EVP_EncryptInit_ex(
            ctx, EVP_aes_128_xts(), nullptr,
            key.data(), tweak.data()) != 1) {
        goto cleanup;
    }

    if (EVP_CIPHER_CTX_set_padding(ctx, 0) != 1) {
        goto cleanup;
    }

    if (EVP_EncryptUpdate(
            ctx, output.data(), &update_size,
            buffer.data() + offset,
            static_cast<int>(NcaXtsSectorSize)) != 1) {
        goto cleanup;
    }

    if (EVP_EncryptFinal_ex(
            ctx, output.data() + update_size, &final_size) != 1) {
        goto cleanup;
    }

    if (update_size + final_size !=
        static_cast<int>(NcaXtsSectorSize)) {
        goto cleanup;
    }

    std::memcpy(
        buffer.data() + offset,
        output.data(),
        NcaXtsSectorSize
    );

    success = true;

cleanup:
    EVP_CIPHER_CTX_free(ctx);
    return success;
}

NcaHeaderBuffer MakePlainHeader(const char* magic) {
    NcaHeaderBuffer header{};

    for (std::size_t i = 0; i < header.size(); ++i) {
        header[i] = static_cast<std::uint8_t>((i * 37 + 11) & 0xFF);
    }

    std::memcpy(header.data() + 0x200, magic, 4);
    return header;
}

bool EncryptHeader(
    NcaHeaderBuffer& header,
    const NcaHeaderKey& key,
    NcaHeaderVersion version
) {
    for (std::size_t sector = 0; sector < 6; ++sector) {
        const std::uint64_t tweak_index =
            version == NcaHeaderVersion::NCA2 && sector >= 2
                ? 0
                : sector;

        if (!EncryptSector(
                header,
                sector * NcaXtsSectorSize,
                tweak_index,
                key)) {
            return false;
        }
    }

    return true;
}

bool RunVersionTest(
    const char* name,
    const char* magic,
    NcaHeaderVersion expected_version
) {
    NcaHeaderKey key{};

    for (std::size_t i = 0; i < key.size(); ++i) {
        key[i] = static_cast<std::uint8_t>(i * 13 + 7);
    }

    NcaHeaderBuffer expected = MakePlainHeader(magic);
    NcaHeaderBuffer encrypted = expected;

    if (!EncryptHeader(encrypted, key, expected_version)) {
        std::cout << "FALLO: " << name << " cifrado sintetico\n";
        return false;
    }

    const auto result = DecryptNcaHeader(encrypted, key);

    const bool passed =
        result.success &&
        result.version == expected_version &&
        encrypted == expected;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << name << '\n';

    return passed;
}

bool RunInvalidSignatureTest() {
    NcaHeaderKey key{};
    key.fill(0x5A);

    NcaHeaderBuffer header{};
    header.fill(0xA7);

    const NcaHeaderBuffer original = header;

    const auto result = DecryptNcaHeader(header, key);

    const bool passed =
        !result.success &&
        result.version == NcaHeaderVersion::Unknown &&
        header == original;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "firma desconocida conserva buffer\n";

    return passed;
}

} // namespace

int main() {
    bool passed = true;

    passed &= RunVersionTest(
        "descifrado NCA3",
        "NCA3",
        NcaHeaderVersion::NCA3
    );

    passed &= RunVersionTest(
        "descifrado NCA2",
        "NCA2",
        NcaHeaderVersion::NCA2
    );

    passed &= RunInvalidSignatureTest();

    if (!passed) {
        std::cout << "NCA HEADER CRYPTO: PRUEBAS FALLIDAS\n";
        return 1;
    }

    std::cout << "NCA HEADER CRYPTO: PRUEBAS SUPERADAS\n";
    return 0;
}
