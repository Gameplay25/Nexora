#include "loader/xci_parser.h"
#include "loader/file_reader.h"

#include <openssl/evp.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using Nexora::Loader::FileReader;
using Nexora::Loader::ParseXci;

static void Put32(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    std::uint32_t value
) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static void Put64(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    std::uint64_t value
) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static std::vector<std::uint8_t> MakeNestedXci() {
    constexpr std::size_t XciHeaderSize = 0x200;
    constexpr std::size_t XciHfs0Offset = 0x10000;

    const std::string partitionName = "secure";
    const std::string fileName = "program.bin";

    const std::size_t rootNamesSize = partitionName.size() + 1;
    const std::size_t rootDataOffset = 0x10 + 0x40 + rootNamesSize;

    const std::size_t nestedNamesSize = fileName.size() + 1;
    const std::size_t nestedDataOffset = 0x10 + 0x40 + nestedNamesSize;
    const std::size_t nestedPayloadSize = 0x204;
    const std::size_t nestedSize = nestedDataOffset + nestedPayloadSize;

    const std::size_t rootSize = rootDataOffset + nestedSize;

    std::vector<std::uint8_t> data(
        XciHfs0Offset + rootSize,
        0
    );

    data[0x100] = 'H';
    data[0x101] = 'E';
    data[0x102] = 'A';
    data[0x103] = 'D';

    Put64(data, 0x130, XciHfs0Offset);
    Put64(data, 0x138, rootDataOffset);

    const std::size_t root = XciHfs0Offset;

    data[root] = 'H';
    data[root + 1] = 'F';
    data[root + 2] = 'S';
    data[root + 3] = '0';

    Put32(data, root + 4, 1);
    Put32(data, root + 8, static_cast<std::uint32_t>(rootNamesSize));

    const std::size_t rootEntry = root + 0x10;

    Put64(data, rootEntry, 0);
    Put64(data, rootEntry + 8, nestedSize);
    Put32(data, rootEntry + 16, 0);
    Put32(data, rootEntry + 20, 0);

    const std::size_t rootNames = root + 0x50;

    for (std::size_t i = 0; i < partitionName.size(); ++i) {
        data[rootNames + i] =
            static_cast<std::uint8_t>(partitionName[i]);
    }

    data[rootNames + partitionName.size()] = 0;

    const std::size_t nested = root + rootDataOffset;

    data[nested] = 'H';
    data[nested + 1] = 'F';
    data[nested + 2] = 'S';
    data[nested + 3] = '0';

    Put32(data, nested + 4, 1);
    Put32(data, nested + 8, static_cast<std::uint32_t>(nestedNamesSize));

    const std::size_t nestedEntry = nested + 0x10;

    Put64(data, nestedEntry, 0);
    Put64(data, nestedEntry + 8, nestedPayloadSize);
    Put32(data, nestedEntry + 16, 0);
    Put32(data, nestedEntry + 20, 0);

    const std::size_t nestedNames = nested + 0x50;

    for (std::size_t i = 0; i < fileName.size(); ++i) {
        data[nestedNames + i] =
            static_cast<std::uint8_t>(fileName[i]);
    }

    data[nestedNames + fileName.size()] = 0;

    for (std::size_t i = 0; i < nestedPayloadSize; ++i) {
        data[nested + nestedDataOffset + i] =
            static_cast<std::uint8_t>(0xA0 + i);
    }

    const std::size_t ncaStart =
        nested + nestedDataOffset;

    data[ncaStart + 0x200] = 'N';
    data[ncaStart + 0x201] = 'C';
    data[ncaStart + 0x202] = 'A';
    data[ncaStart + 0x203] = '3';

    unsigned int digestSize = 0;

    if (EVP_Digest(
            data.data() + XciHfs0Offset,
            rootDataOffset,
            data.data() + 0x140,
            &digestSize,
            EVP_sha256(),
            nullptr
        ) != 1 || digestSize != 32) {
        return {};
    }

    return data;
}

static bool RunCase(
    const char* label,
    const std::vector<std::uint8_t>& data,
    bool expectedValid,
    std::size_t expectedNcaCount = 1
) {
    const char* path = "nexora_xci_partition_test.bin";

    {
        std::ofstream file(path, std::ios::binary);

        if (!file.is_open()) {
            return false;
        }

        file.write(
            reinterpret_cast<const char*>(data.data()),
            static_cast<std::streamsize>(data.size())
        );

        if (!file) {
            return false;
        }
    }

    FileReader reader;

    if (!reader.Open(path)) {
        std::remove(path);
        return false;
    }

    const auto result = ParseXci(reader);

    bool passed = result.valid == expectedValid;

    if (expectedValid && passed) {
        passed =
            result.partitions.size() == 1 &&
            result.partitions[0].name == "secure" &&
            result.partitions[0].offset == 0x10000 + 0x57 &&
            result.partitions[0].size == 0x260 &&
            result.partitions[0].hfs0.valid &&
            result.partitions[0].hfs0.entries.size() == 1 &&
            result.partitions[0].hfs0.entries[0].name == "program.bin" &&
            result.partitions[0].hfs0.entries[0].size == 0x204 &&
            result.partitions[0].nca_files.size() == expectedNcaCount;

        if (passed && expectedNcaCount == 1) {
            const auto& nca = result.partitions[0].nca_files[0];

            passed =
                nca.name == "program.bin" &&
                nca.offset == 0x10000 + 0x57 + 0x5C &&
                nca.size == 0x204;
        }
    }

    reader.Close();
    std::remove(path);

    std::cout << label << ": "
              << (passed ? "OK" : "FALLO");

    if (!passed) {
        std::cout << " (" << result.error << ")";
    }

    std::cout << '\n';
    return passed;
}

int main() {
    const auto valid = MakeNestedXci();

    if (valid.empty()) {
        std::cout << "No se pudo crear el XCI de prueba\n";
        return 1;
    }

    if (!RunCase(
            "XCI: particion secure con HFS0 anidado",
            valid,
            true
        )) {
        return 2;
    }

    const std::size_t ncaSignatureOffset =
        0x10000 + 0x57 + 0x5C + 0x200;

    auto nca0 = valid;
    nca0[ncaSignatureOffset + 3] = '0';

    if (!RunCase(
            "XCI: deteccion de firma NCA0",
            nca0,
            true
        )) {
        return 7;
    }

    auto nca2 = valid;
    nca2[ncaSignatureOffset + 3] = '2';

    if (!RunCase(
            "XCI: deteccion de firma NCA2",
            nca2,
            true
        )) {
        return 8;
    }

    auto badNcaSignature = valid;
    badNcaSignature[ncaSignatureOffset + 3] = 'X';

    if (!RunCase(
            "XCI: ignora archivo con firma NCA incorrecta",
            badNcaSignature,
            true,
            0
        )) {
        return 6;
    }

    auto badNestedMagic = valid;
    badNestedMagic[0x10000 + 0x57] = 'X';

    if (!RunCase(
            "XCI: rechazo de firma HFS0 anidada incorrecta",
            badNestedMagic,
            false
        )) {
        return 3;
    }

    auto oversizedNestedFile = valid;
    Put64(oversizedNestedFile, 0x10000 + 0x57 + 0x18, 0x205);

    if (!RunCase(
            "XCI: rechazo de archivo fuera de particion anidada",
            oversizedNestedFile,
            false
        )) {
        return 4;
    }

    auto truncatedPartition = valid;
    Put64(truncatedPartition, 0x10000 + 0x18, 0x25F);

    if (!RunCase(
            "XCI: rechazo de particion anidada truncada",
            truncatedPartition,
            false
        )) {
        return 5;
    }

    std::cout << "NEXORA XCI PARTITION TEST: todas las pruebas superadas\n";
    return 0;
}
