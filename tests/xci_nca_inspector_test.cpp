#include "loader/xci_nca_inspector.h"

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr std::size_t XciHfs0Offset = 0x10000;
constexpr std::size_t NcaSize = 0x2000;

const char* XciPath = "nexora_xci_nca_inspector_test.xci";
const char* KeysPath = "nexora_xci_nca_inspector_test.keys";

NcaHeaderKey MakeKey() {
    NcaHeaderKey key{};

    for (std::size_t i = 0; i < key.size(); ++i) {
        key[i] = static_cast<std::uint8_t>(i * 13 + 7);
    }

    return key;
}

void Put32(
    std::uint8_t* data,
    std::size_t offset,
    std::uint32_t value
) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

void Put64(
    std::uint8_t* data,
    std::size_t offset,
    std::uint64_t value
) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

NcaHeaderBuffer MakePlainHeader(bool invalid_distribution) {
    NcaHeaderBuffer header{};

    std::memcpy(header.data() + 0x200, "NCA3", 4);

    header[0x204] = invalid_distribution ? 2 : 0;
    header[0x205] = 1;
    header[0x206] = 2;
    header[0x207] = 3;

    Put64(header.data(), 0x208, NcaSize);
    Put64(header.data(), 0x210, 0x0100000000010000ULL);

    Put32(header.data(), 0x218, 0x12345678);
    Put32(header.data(), 0x21C, 0x87654321);

    header[0x220] = 4;
    header[0x221] = 5;

    for (std::size_t i = 0; i < 16; ++i) {
        header[0x230 + i] =
            static_cast<std::uint8_t>(i + 1);
    }

    Put32(header.data(), 0x240, 6);
    Put32(header.data(), 0x244, 8);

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
    const NcaHeaderKey& key
) {
    for (std::size_t sector = 0; sector < 6; ++sector) {
        if (!EncryptSector(
                header,
                sector * NcaXtsSectorSize,
                sector,
                key)) {
            return false;
        }
    }

    return true;
}

std::vector<std::uint8_t> MakeXci(
    const NcaHeaderKey& key,
    bool invalid_distribution
) {
    const std::string partition_name = "secure";
    const std::string file_name = "program.nca";

    const std::size_t root_names_size =
        partition_name.size() + 1;

    const std::size_t root_data_offset =
        0x10 + 0x40 + root_names_size;

    const std::size_t nested_names_size =
        file_name.size() + 1;

    const std::size_t nested_data_offset =
        0x10 + 0x40 + nested_names_size;

    const std::size_t nested_size =
        nested_data_offset + NcaSize;

    const std::size_t root_size =
        root_data_offset + nested_size;

    std::vector<std::uint8_t> data(
        XciHfs0Offset + root_size,
        0
    );

    // XCI header.
    std::memcpy(data.data() + 0x100, "HEAD", 4);

    Put64(data.data(), 0x130, XciHfs0Offset);
    Put64(data.data(), 0x138, root_data_offset);

    // Root HFS0.
    const std::size_t root = XciHfs0Offset;

    std::memcpy(data.data() + root, "HFS0", 4);

    Put32(data.data(), root + 4, 1);
    Put32(
        data.data(),
        root + 8,
        static_cast<std::uint32_t>(root_names_size)
    );

    const std::size_t root_entry = root + 0x10;

    Put64(data.data(), root_entry, 0);
    Put64(data.data(), root_entry + 8, nested_size);
    Put32(data.data(), root_entry + 16, 0);
    Put32(data.data(), root_entry + 20, 0);

    const std::size_t root_names = root + 0x50;

    std::memcpy(
        data.data() + root_names,
        partition_name.c_str(),
        root_names_size
    );

    // Nested HFS0 inside secure.
    const std::size_t nested = root + root_data_offset;

    std::memcpy(data.data() + nested, "HFS0", 4);

    Put32(data.data(), nested + 4, 1);
    Put32(
        data.data(),
        nested + 8,
        static_cast<std::uint32_t>(nested_names_size)
    );

    const std::size_t nested_entry = nested + 0x10;

    Put64(data.data(), nested_entry, 0);
    Put64(data.data(), nested_entry + 8, NcaSize);
    Put32(data.data(), nested_entry + 16, 0);
    Put32(data.data(), nested_entry + 20, 0);

    const std::size_t nested_names = nested + 0x50;

    std::memcpy(
        data.data() + nested_names,
        file_name.c_str(),
        nested_names_size
    );

    // Encrypted NCA3 header inside the NCA payload.
    NcaHeaderBuffer header =
        MakePlainHeader(invalid_distribution);

    if (!EncryptHeader(header, key)) {
        return {};
    }

    const std::size_t nca_start =
        nested + nested_data_offset;

    std::copy(
        header.begin(),
        header.end(),
        data.begin() + nca_start
    );

    // SHA-256 of the root HFS0 header.
    unsigned int digest_size = 0;

    if (EVP_Digest(
            data.data() + XciHfs0Offset,
            root_data_offset,
            data.data() + 0x140,
            &digest_size,
            EVP_sha256(),
            nullptr
        ) != 1 || digest_size != 32) {
        return {};
    }

    return data;
}

bool WriteKeyFile(const NcaHeaderKey& key) {
    std::ofstream file(KeysPath, std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    static constexpr char hex[] = "0123456789ABCDEF";

    file << "header_key=";

    for (std::uint8_t byte : key) {
        file << hex[byte >> 4] << hex[byte & 0x0F];
    }

    file << '\n';

    return file.good();
}

bool WriteXci(const std::vector<std::uint8_t>& data) {
    std::ofstream file(
        XciPath,
        std::ios::binary | std::ios::trunc
    );

    if (!file.is_open()) {
        return false;
    }

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );

    return file.good();
}

bool RunValidIntegrationTest(
    const NcaHeaderKey& key,
    const std::vector<std::uint8_t>& data
) {
    if (!WriteXci(data) || !WriteKeyFile(key)) {
        std::cout << "FALLO: preparacion de fixture valido\n";
        return false;
    }

    KeyManager manager;

    if (!manager.Load(KeysPath)) {
        std::cout << "FALLO: carga de clave sintetica\n";
        return false;
    }

    FileReader reader;

    if (!reader.Open(XciPath)) {
        std::cout << "FALLO: apertura del XCI\n";
        return false;
    }

    const XciResult xci = ParseXci(reader);

    if (!xci.valid) {
        std::cout << "FALLO: ParseXci: " << xci.error << '\n';
        return false;
    }

    const auto result =
        InspectXciNcaFiles(reader, xci, manager);

    const std::uint64_t expected_offset =
        XciHfs0Offset + 0x57 + 0x5C;

    bool passed =
        result.success &&
        result.inspected_count == 1 &&
        result.valid_count == 1 &&
        result.invalid_count == 0 &&
        result.files.size() == 1;

    if (passed) {
        const auto& entry = result.files[0];

        passed =
            entry.partition_name == "secure" &&
            entry.file_name == "program.nca" &&
            entry.offset == expected_offset &&
            entry.size == NcaSize &&
            entry.inspection.success &&
            entry.inspection.version == NcaHeaderVersion::NCA3 &&
            entry.inspection.nca.valid &&
            entry.inspection.nca.info.magic == "NCA3" &&
            entry.inspection.nca.info.declared_size == NcaSize &&
            entry.inspection.nca.info.title_id ==
                0x0100000000010000ULL &&
            entry.inspection.nca.info.content_index ==
                0x12345678 &&
            entry.inspection.nca.info.sections[0].present &&
            entry.inspection.nca.info.sections[0].offset == 0xC00 &&
            entry.inspection.nca.info.sections[0].size == 0x400;
    }

    if (!passed) {
        std::cout << "Detalles: success=" << result.success
                  << " inspected=" << result.inspected_count
                  << " valid=" << result.valid_count
                  << " invalid=" << result.invalid_count;

        if (!result.error.empty()) {
            std::cout << " error=" << result.error;
        }

        if (!result.files.empty()) {
            std::cout << " nca_error="
                      << result.files[0].inspection.error;
        }

        std::cout << '\n';
    }

    reader.Close();
    manager.Clear();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "integracion completa XCI -> NCA3\n";

    return passed;
}

bool RunInvalidMetadataTest(
    const NcaHeaderKey& key,
    const std::vector<std::uint8_t>& data
) {
    if (!WriteXci(data)) {
        return false;
    }

    KeyManager manager;

    if (!manager.Load(KeysPath)) {
        return false;
    }

    FileReader reader;

    if (!reader.Open(XciPath)) {
        return false;
    }

    const XciResult xci = ParseXci(reader);

    if (!xci.valid) {
        std::cout << "FALLO: fixture NCA invalido no produjo XCI valido\n";
        return false;
    }

    const auto result =
        InspectXciNcaFiles(reader, xci, manager);

    const bool passed =
        result.success &&
        result.inspected_count == 1 &&
        result.valid_count == 0 &&
        result.invalid_count == 1 &&
        result.files.size() == 1 &&
        !result.files[0].inspection.success &&
        !result.files[0].inspection.error.empty();

    if (!passed && !result.files.empty()) {
        std::cout << "Error NCA: "
                  << result.files[0].inspection.error << '\n';
    }

    reader.Close();
    manager.Clear();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "conteo de NCA con metadatos invalidos\n";

    return passed;
}

bool RunMissingKeyTest(
    const std::vector<std::uint8_t>& data
) {
    if (!WriteXci(data)) {
        return false;
    }

    KeyManager manager;
    FileReader reader;

    if (!reader.Open(XciPath)) {
        return false;
    }

    const XciResult xci = ParseXci(reader);

    if (!xci.valid) {
        return false;
    }

    const auto result =
        InspectXciNcaFiles(reader, xci, manager);

    const bool passed =
        !result.success &&
        result.inspected_count == 0 &&
        result.valid_count == 0 &&
        result.invalid_count == 0 &&
        result.files.empty();

    reader.Close();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de clave ausente\n";

    return passed;
}

} // namespace

int main() {
    const NcaHeaderKey key = MakeKey();

    const auto valid_xci = MakeXci(key, false);
    const auto invalid_xci = MakeXci(key, true);

    if (valid_xci.empty() || invalid_xci.empty()) {
        std::cout << "FALLO: no se pudieron construir los fixtures\n";
        return 1;
    }

    bool passed = true;

    passed &= RunValidIntegrationTest(key, valid_xci);
    passed &= RunInvalidMetadataTest(key, invalid_xci);
    passed &= RunMissingKeyTest(valid_xci);

    std::remove(XciPath);
    std::remove(KeysPath);

    std::cout << (passed
        ? "XCI NCA INSPECTOR: PRUEBAS SUPERADAS\n"
        : "XCI NCA INSPECTOR: PRUEBAS FALLIDAS\n");

    return passed ? 0 : 1;
}
