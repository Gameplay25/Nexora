#include "loader/xci_parser.h"
#include "loader/file_reader.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <openssl/evp.h>

using Nexora::Loader::FileReader;
using Nexora::Loader::ParseXci;

static void Put32(std::vector<std::uint8_t>& data,
                  std::size_t offset, std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static void Put64(std::vector<std::uint8_t>& data,
                  std::size_t offset, std::uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static std::vector<std::uint8_t> MakeValidXci() {
    constexpr std::size_t XciHeaderSize = 0x200;
    constexpr std::uint64_t Hfs0Offset = 0x10000;

    const std::string name = "secure.nca";
    const std::size_t namesSize = name.size() + 1;
    const std::size_t hfs0DataOffset = 0x10 + 0x40 + namesSize;
    const std::size_t hfs0Size = hfs0DataOffset + 8;

    std::vector<std::uint8_t> data(
        Hfs0Offset + hfs0Size, 0
    );

    data[0x100] = 'H';
    data[0x101] = 'E';
    data[0x102] = 'A';
    data[0x103] = 'D';

    Put64(data, 0x130, Hfs0Offset);
    Put64(data, 0x138, hfs0DataOffset);

    const std::size_t base = static_cast<std::size_t>(Hfs0Offset);

    data[base] = 'H';
    data[base + 1] = 'F';
    data[base + 2] = 'S';
    data[base + 3] = '0';

    Put32(data, base + 4, 1);
    Put32(data, base + 8, static_cast<std::uint32_t>(namesSize));
    Put32(data, base + 0x0C, 0xDEADBEEF);

    const std::size_t entry = base + 0x10;

    Put64(data, entry, 0);
    Put64(data, entry + 8, 8);
    Put32(data, entry + 16, 0);
    Put32(data, entry + 20, 4);

    for (std::size_t i = 0; i < 32; ++i) {
        data[entry + 0x20 + i] =
            static_cast<std::uint8_t>(i + 1);
    }

    const std::size_t namesOffset = base + 0x50;

    for (std::size_t i = 0; i < name.size(); ++i) {
        data[namesOffset + i] =
            static_cast<std::uint8_t>(name[i]);
    }

    data[namesOffset + name.size()] = 0;

    for (std::size_t i = 0; i < 8; ++i) {
        data[base + hfs0DataOffset + i] =
            static_cast<std::uint8_t>(0xA0 + i);
    }

    unsigned int digestSize = 0;
    if (EVP_Digest(
            data.data() + Hfs0Offset,
            hfs0DataOffset,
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
    const std::string& name,
    const std::vector<std::uint8_t>& data,
    bool expectedValid
) {
    const char* path = "nexora_xci_parser_test.bin";

    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;

        if (!data.empty()) {
            file.write(
                reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size())
            );
        }

        if (!file) {
            std::remove(path);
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
            result.hfs0_offset == 0x10000 &&
            result.hfs0_header_size == 0x5B &&
            result.hfs0_region_size == 0x63 &&
            result.hfs0.valid &&
            result.hfs0.entries.size() == 1 &&
            result.hfs0.entries[0].name == "secure.nca" &&
            result.hfs0.entries[0].size == 8 &&
            result.hfs0.entries[0].hashed_size == 4 &&
            result.hfs0.entries[0].hash.size() == 32;
    }

    reader.Close();
    std::remove(path);

    std::cout << name << ": "
              << (passed ? "OK" : "FALLO");

    if (!passed) {
        std::cout << " (" << result.error << ")";
    }

    std::cout << '\n';
    return passed;
}

int main() {
    auto valid = MakeValidXci();

    if (!RunCase(
            "XCI: particion HFS0 y entrada validas",
            valid, true
        )) return 1;

    auto badHash = valid;
    badHash[0x140] ^= 0x01;
    if (!RunCase(
            "XCI: rechazo de hash SHA-256 incorrecto",
            badHash, false
        )) return 12;

    auto modifiedHfs0Header = valid;
    modifiedHfs0Header[0x10000 + 0x0C] ^= 0x01;
    if (!RunCase(
            "XCI: rechazo de encabezado HFS0 modificado",
            modifiedHfs0Header, false
        )) return 13;

    auto badMagic = valid;
    badMagic[0x100] = 'B';

    if (!RunCase(
            "XCI: rechazo de firma incorrecta",
            badMagic, false
        )) return 2;

    auto badOffset = valid;
    Put64(badOffset, 0x130, 0x1F0);

    if (!RunCase(
            "XCI: rechazo de offset pequeno",
            badOffset, false
        )) return 3;

    auto badSize = valid;
    Put64(badSize, 0x138, 0x0F);

    if (!RunCase(
            "XCI: rechazo de region pequena",
            badSize, false
        )) return 4;

    auto mismatchedHeader = valid;
    Put64(mismatchedHeader, 0x138, 0x5A);
    if (!RunCase(
            "XCI: rechazo de tamano HFS0 inconsistente",
            mismatchedHeader, false
        )) return 11;

    auto outside = valid;
    Put64(outside, 0x130, outside.size() + 1);

    if (!RunCase(
            "XCI: rechazo de offset fuera del archivo",
            outside, false
        )) return 5;

    auto truncated = valid;
    Put64(truncated, 0x138, 0x1000);

    if (!RunCase(
            "XCI: rechazo de region truncada",
            truncated, false
        )) return 6;

    auto wrongHfs0 = valid;
    wrongHfs0[0x10000] = 'P';

    if (!RunCase(
            "XCI: rechazo de firma HFS0 incorrecta",
            wrongHfs0, false
        )) return 7;

    auto corruptHfs0 = valid;
    Put32(corruptHfs0, 0x10000 + 0x10 + 0x10, 100);

    if (!RunCase(
            "XCI: rechazo de tabla HFS0 corrupta",
            corruptHfs0, false
        )) return 8;

    std::vector<std::uint8_t> shortFile(0x1FF, 0);

    if (!RunCase(
            "XCI: rechazo de encabezado incompleto",
            shortFile, false
        )) return 9;

    FileReader closedReader;
    const auto closedResult = ParseXci(closedReader);

    if (closedResult.valid) return 10;

    std::cout << "XCI: rechazo de lector cerrado: OK\n";
    std::cout << "NEXORA XCI PARSER: todas las pruebas superadas\n";

    return 0;
}
