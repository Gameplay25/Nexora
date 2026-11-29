#include "loader/nca_header_inspector.h"

#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>

#include <openssl/evp.h>

using namespace Nexora::Loader;

namespace {

constexpr std::uint64_t TestOffset = 0x40;
constexpr std::uint64_t TestNcaSize = 0x2000;
constexpr const char* TestPath = "nexora_nca_header_inspector_test.bin";

NcaHeaderKey MakeKey() {
    NcaHeaderKey key{};

    for (std::size_t i = 0; i < key.size(); ++i) {
        key[i] = static_cast<std::uint8_t>(i * 13 + 7);
    }

    return key;
}

void Put32(
    NcaHeaderBuffer& data,
    std::size_t offset,
    std::uint32_t value
) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

void Put64(
    NcaHeaderBuffer& data,
    std::size_t offset,
    std::uint64_t value
) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

NcaHeaderBuffer MakePlainHeader(
    const char* magic,
    bool invalid_distribution = false
) {
    NcaHeaderBuffer header{};

    std::memcpy(header.data() + 0x200, magic, 4);

    header[0x204] = invalid_distribution ? 2 : 0;
    header[0x205] = 1;
    header[0x206] = 2;
    header[0x207] = 3;

    Put64(header, 0x208, TestNcaSize);
    Put64(header, 0x210, 0x0100000000010000ULL);

    Put32(header, 0x218, 0x12345678);
    Put32(header, 0x21C, 0x87654321);

    header[0x220] = 4;
    header[0x221] = 5;

    for (std::size_t i = 0; i < 16; ++i) {
        header[0x230 + i] =
            static_cast<std::uint8_t>(i + 1);
    }

    // Una sección válida: media units 6..8.
    Put32(header, 0x240, 6);
    Put32(header, 0x244, 8);

    return header;
}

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

    std::array<
        std::uint8_t,
        NcaXtsSectorSize + EVP_MAX_BLOCK_LENGTH
    > output{};

    int update_size = 0;
    int final_size = 0;
    bool success = false;

    if (EVP_EncryptInit_ex(
            ctx,
            EVP_aes_128_xts(),
            nullptr,
            key.data(),
            tweak.data()) != 1) {
        goto cleanup;
    }

    if (EVP_CIPHER_CTX_set_padding(ctx, 0) != 1) {
        goto cleanup;
    }

    if (EVP_EncryptUpdate(
            ctx,
            output.data(),
            &update_size,
            buffer.data() + offset,
            static_cast<int>(NcaXtsSectorSize)) != 1) {
        goto cleanup;
    }

    if (EVP_EncryptFinal_ex(
            ctx,
            output.data() + update_size,
            &final_size) != 1) {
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

bool WriteFixture(
    const NcaHeaderBuffer& encrypted_header
) {
    std::vector<std::uint8_t> file(
        TestOffset + TestNcaSize,
        0xEE
    );

    std::copy(
        encrypted_header.begin(),
        encrypted_header.end(),
        file.begin() + static_cast<std::size_t>(TestOffset)
    );

    std::ofstream output(
        TestPath,
        std::ios::binary | std::ios::trunc
    );

    if (!output.is_open()) {
        return false;
    }

    output.write(
        reinterpret_cast<const char*>(file.data()),
        static_cast<std::streamsize>(file.size())
    );

    return static_cast<bool>(output);
}

bool RunValidVersionTest(
    const char* name,
    const char* magic,
    NcaHeaderVersion expected_version
) {
    const NcaHeaderKey key = MakeKey();

    NcaHeaderBuffer encrypted =
        MakePlainHeader(magic);

    if (!EncryptHeader(encrypted, key, expected_version) ||
        !WriteFixture(encrypted)) {
        std::cout << "FALLO: " << name
                  << " (preparacion)\n";
        return false;
    }

    FileReader reader;

    if (!reader.Open(TestPath)) {
        std::remove(TestPath);
        std::cout << "FALLO: " << name
                  << " (apertura)\n";
        return false;
    }

    const auto result = InspectNcaHeader(
        reader,
        TestOffset,
        TestNcaSize,
        key
    );

    const bool passed =
        result.success &&
        result.version == expected_version &&
        result.nca.valid &&
        result.nca.info.magic == magic &&
        result.nca.info.declared_size == TestNcaSize &&
        result.nca.info.title_id == 0x0100000000010000ULL &&
        result.nca.info.content_index == 0x12345678 &&
        result.nca.info.sections[0].present &&
        result.nca.info.sections[0].offset == 0xC00 &&
        result.nca.info.sections[0].size == 0x400;

    reader.Close();
    std::remove(TestPath);

    std::cout << (passed ? "OK: " : "FALLO: ")
              << name;

    if (!passed) {
        std::cout << " (" << result.error << ")";
    }

    std::cout << '\n';
    return passed;
}

bool RunInvalidDistributionTest() {
    const NcaHeaderKey key = MakeKey();

    NcaHeaderBuffer encrypted =
        MakePlainHeader("NCA3", true);

    if (!EncryptHeader(
            encrypted, key, NcaHeaderVersion::NCA3) ||
        !WriteFixture(encrypted)) {
        return false;
    }

    FileReader reader;

    if (!reader.Open(TestPath)) {
        std::remove(TestPath);
        return false;
    }

    const auto result = InspectNcaHeader(
        reader, TestOffset, TestNcaSize, key
    );

    const bool passed =
        !result.success &&
        !result.nca.valid &&
        result.error == "Tipo de distribucion NCA no valido";

    reader.Close();
    std::remove(TestPath);

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de metadatos invalidos\n";

    return passed;
}

bool RunShortRangeTest() {
    const NcaHeaderKey key = MakeKey();

    NcaHeaderBuffer encrypted =
        MakePlainHeader("NCA3");

    if (!EncryptHeader(
            encrypted, key, NcaHeaderVersion::NCA3) ||
        !WriteFixture(encrypted)) {
        return false;
    }

    FileReader reader;

    if (!reader.Open(TestPath)) {
        std::remove(TestPath);
        return false;
    }

    const auto result = InspectNcaHeader(
        reader, TestOffset, 0xBFF, key
    );

    const bool passed = !result.success;

    reader.Close();
    std::remove(TestPath);

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de rango menor que cabecera\n";

    return passed;
}

bool RunOutsideFileTest() {
    const NcaHeaderKey key = MakeKey();

    NcaHeaderBuffer encrypted =
        MakePlainHeader("NCA3");

    if (!EncryptHeader(
            encrypted, key, NcaHeaderVersion::NCA3) ||
        !WriteFixture(encrypted)) {
        return false;
    }

    FileReader reader;

    if (!reader.Open(TestPath)) {
        std::remove(TestPath);
        return false;
    }

    const auto result = InspectNcaHeader(
        reader,
        reader.Size() - 0x400,
        0xC00,
        key
    );

    const bool passed = !result.success;

    reader.Close();
    std::remove(TestPath);

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de rango fuera del archivo\n";

    return passed;
}

bool RunClosedReaderTest() {
    FileReader reader;
    const NcaHeaderKey key = MakeKey();

    const auto result = InspectNcaHeader(
        reader, 0, TestNcaSize, key
    );

    const bool passed = !result.success;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de lector cerrado\n";

    return passed;
}

} // namespace

int main() {
    bool passed = true;

    passed &= RunValidVersionTest(
        "inspeccion integral NCA3",
        "NCA3",
        NcaHeaderVersion::NCA3
    );

    passed &= RunValidVersionTest(
        "inspeccion integral NCA2",
        "NCA2",
        NcaHeaderVersion::NCA2
    );

    passed &= RunInvalidDistributionTest();
    passed &= RunShortRangeTest();
    passed &= RunOutsideFileTest();
    passed &= RunClosedReaderTest();

    std::remove(TestPath);

    if (!passed) {
        std::cout << "NCA HEADER INSPECTOR: PRUEBAS FALLIDAS\n";
        return 1;
    }

    std::cout << "NCA HEADER INSPECTOR: PRUEBAS SUPERADAS\n";
    return 0;
}
