#include "loader/nsp_nca_inspector.h"

#include <openssl/evp.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr std::size_t NcaSize = 0x2000;
constexpr const char* PackagePath = "nexora_nsp_nca_inspector_test.nsp";
constexpr const char* KeysPath = "nexora_nsp_nca_inspector_test.keys";

NcaHeaderKey MakeKey() {
    NcaHeaderKey key{};
    for (std::size_t i = 0; i < key.size(); ++i) {
        key[i] = static_cast<std::uint8_t>(i * 13 + 7);
    }
    return key;
}

void Put32(std::uint8_t* data, std::size_t offset, std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

void Put64(std::uint8_t* data, std::size_t offset, std::uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

NcaHeaderBuffer MakePlainHeader(bool invalid) {
    NcaHeaderBuffer header{};
    std::memcpy(header.data() + 0x200, "NCA3", 4);

    header[0x204] = invalid ? 2 : 0;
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
        header[0x230 + i] = static_cast<std::uint8_t>(i + 1);
    }

    Put32(header.data(), 0x240, 6);
    Put32(header.data(), 0x244, 8);
    return header;
}

bool EncryptHeader(NcaHeaderBuffer& header, const NcaHeaderKey& key) {
    for (std::size_t sector = 0; sector < 6; ++sector) {
        std::array<std::uint8_t, 16> tweak{};
        const std::uint64_t index = sector;

        for (std::size_t i = 0; i < 8; ++i) {
            tweak[15 - i] =
                static_cast<std::uint8_t>(index >> (i * 8));
        }

        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        if (ctx == nullptr) {
            return false;
        }

        std::array<std::uint8_t, 0x220> output{};
        int written = 0;
        int final_written = 0;

        const std::size_t offset = sector * 0x200;

        bool ok =
            EVP_EncryptInit_ex(
                ctx, EVP_aes_128_xts(), nullptr,
                key.data(), tweak.data()
            ) == 1 &&
            EVP_CIPHER_CTX_set_padding(ctx, 0) == 1 &&
            EVP_EncryptUpdate(
                ctx, output.data(), &written,
                header.data() + offset, 0x200
            ) == 1 &&
            EVP_EncryptFinal_ex(
                ctx, output.data() + written, &final_written
            ) == 1 &&
            written + final_written == 0x200;

        if (ok) {
            std::memcpy(header.data() + offset, output.data(), 0x200);
        }

        EVP_CIPHER_CTX_free(ctx);

        if (!ok) {
            return false;
        }
    }

    return true;
}

std::vector<std::uint8_t> MakePackage(const NcaHeaderKey& key) {
    const std::string names = std::string("good.nca\0bad.nca\0", 17);
    const std::size_t data_offset = 0x10 + 2 * 0x18 + names.size();

    std::vector<std::uint8_t> data(
        data_offset + 2 * NcaSize, 0
    );

    std::memcpy(data.data(), "PFS0", 4);
    Put32(data.data(), 4, 2);
    Put32(data.data(), 8, static_cast<std::uint32_t>(names.size()));

    const std::size_t entries = 0x10;

    Put64(data.data(), entries, 0);
    Put64(data.data(), entries + 8, NcaSize);
    Put32(data.data(), entries + 16, 0);

    Put64(data.data(), entries + 0x18, NcaSize);
    Put64(data.data(), entries + 0x20, NcaSize);
    Put32(data.data(), entries + 0x28, 9);

    std::memcpy(data.data() + 0x10 + 0x30, names.data(), names.size());

    for (std::size_t i = 0; i < 2; ++i) {
        NcaHeaderBuffer header = MakePlainHeader(i == 1);

        if (!EncryptHeader(header, key)) {
            return {};
        }

        std::memcpy(
            data.data() + data_offset + i * NcaSize,
            header.data(),
            header.size()
        );
    }

    return data;
}

bool WritePackage(const std::vector<std::uint8_t>& data) {
    std::ofstream file(PackagePath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );
    return file.good();
}

bool WriteKey(const NcaHeaderKey& key) {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::ofstream file(KeysPath, std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    file << "header_key=";
    for (std::uint8_t byte : key) {
        file << hex[byte >> 4] << hex[byte & 0x0F];
    }
    file << '\n';

    return file.good();
}

bool RunIntegrationTest(
    const std::vector<std::uint8_t>& package,
    const NcaHeaderKey& key
) {
    if (!WritePackage(package) || !WriteKey(key)) {
        return false;
    }

    KeyManager manager;
    FileReader reader;

    if (!manager.Load(KeysPath) || !reader.Open(PackagePath)) {
        return false;
    }

    const NspResult nsp = ParseNsp(reader);
    const auto result = InspectNspNcaFiles(reader, nsp, manager);

    const bool passed =
        nsp.valid &&
        result.success &&
        result.inspected_count == 2 &&
        result.valid_count == 1 &&
        result.invalid_count == 1 &&
        result.files.size() == 2 &&
        result.files[0].file_name == "good.nca" &&
        result.files[0].inspection.success &&
        result.files[0].inspection.version == NcaHeaderVersion::NCA3 &&
        result.files[1].file_name == "bad.nca" &&
        !result.files[1].inspection.success;

    if (!passed) {
        std::cout << "Integracion: success=" << result.success
                  << " inspected=" << result.inspected_count
                  << " valid=" << result.valid_count
                  << " invalid=" << result.invalid_count
                  << " error=" << result.error << '\n';

        for (const auto& entry : result.files) {
            std::cout << entry.file_name << ": "
                      << entry.inspection.error << '\n';
        }
    }

    reader.Close();
    manager.Clear();
    std::cout << (passed ? "OK: " : "FALLO: ")
              << "NSP -> NCA3 y metadata invalida\n";
    return passed;
}

bool RunMissingKeyTest(const std::vector<std::uint8_t>& package) {
    if (!WritePackage(package)) {
        return false;
    }

    KeyManager manager;
    FileReader reader;

    if (!reader.Open(PackagePath)) {
        return false;
    }

    const NspResult nsp = ParseNsp(reader);
    const auto result = InspectNspNcaFiles(reader, nsp, manager);

    const bool passed =
        nsp.valid &&
        !result.success &&
        result.files.empty() &&
        result.inspected_count == 0;

    reader.Close();
    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de clave ausente\n";
    return passed;
}

bool RunPackageBoundaryTest(
    const std::vector<std::uint8_t>& package,
    const NcaHeaderKey& key
) {
    if (!WritePackage(package) || !WriteKey(key)) {
        return false;
    }

    KeyManager manager;
    FileReader reader;

    if (!manager.Load(KeysPath) || !reader.Open(PackagePath)) {
        return false;
    }

    NspResult nsp = ParseNsp(reader);
    if (!nsp.valid || nsp.nca_files.empty()) {
        return false;
    }

    nsp.nca_files[0].offset =
        nsp.pfs0_offset + nsp.package_size + 1;

    const auto result = InspectNspNcaFiles(reader, nsp, manager);

    const bool passed =
        result.success &&
        result.inspected_count == 2 &&
        result.valid_count == 0 &&
        result.invalid_count == 2 &&
        !result.files[0].inspection.success &&
        !result.files[0].inspection.error.empty();

    reader.Close();
    manager.Clear();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "proteccion de limites del paquete NSP\n";
    return passed;
}

bool RunInvalidAndClosedReaderTests() {
    KeyManager manager;
    FileReader reader;

    NspResult invalid;
    const auto invalid_result =
        InspectNspNcaFiles(reader, invalid, manager);

    const bool closed_rejected =
        !invalid_result.success &&
        !invalid_result.error.empty();

    std::cout << (closed_rejected ? "OK: " : "FALLO: ")
              << "rechazo de lector cerrado\n";

    return closed_rejected;
}

}

int main() {
    const NcaHeaderKey key = MakeKey();
    const auto package = MakePackage(key);

    if (package.empty()) {
        std::cout << "FALLO: no se pudo construir el paquete NSP\n";
        return 1;
    }

    bool passed = true;

    passed = RunIntegrationTest(package, key) && passed;
    passed = RunMissingKeyTest(package) && passed;
    passed = RunPackageBoundaryTest(package, key) && passed;
    passed = RunInvalidAndClosedReaderTests() && passed;

    std::remove(PackagePath);
    std::remove(KeysPath);

    std::cout << (passed
        ? "NEXORA NSP NCA INSPECTOR: todas las pruebas superadas\n"
        : "NEXORA NSP NCA INSPECTOR: hay pruebas fallidas\n");

    return passed ? 0 : 1;
}
