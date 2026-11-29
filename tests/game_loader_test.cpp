#include "loader/game_loader.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* PackagePath = "nexora_game_loader_test.nsp";
constexpr const char* KeysPath = "nexora_game_loader_test.keys";
constexpr std::size_t NcaSize = 0xC00;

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

std::vector<std::uint8_t> MakePackage() {
    const std::string names("bad.nca\0", 8);
    const std::size_t data_offset = 0x10 + 0x18 + names.size();

    std::vector<std::uint8_t> data(data_offset + NcaSize, 0);

    std::memcpy(data.data(), "PFS0", 4);
    Put32(data.data(), 4, 1);
    Put32(data.data(), 8, static_cast<std::uint32_t>(names.size()));

    Put64(data.data(), 0x10, 0);
    Put64(data.data(), 0x18, NcaSize);
    Put32(data.data(), 0x20, 0);

    std::memcpy(data.data() + 0x28, names.data(), names.size());

    return data;
}

bool WriteFile(
    const char* path,
    const std::vector<std::uint8_t>& data
) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );

    return file.good();
}

bool WriteKeys() {
    std::ofstream file(KeysPath, std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    file << "header_key=" << std::string(64, '0') << '\n';
    return file.good();
}

bool RunNspIntegrationTest() {
    const auto package = MakePackage();

    if (!WriteFile(PackagePath, package) || !WriteKeys()) {
        return false;
    }

    KeyManager keys;
    FileReader reader;

    if (!keys.Load(KeysPath) || !reader.Open(PackagePath)) {
        return false;
    }

    const GameLoadResult result = LoadGame(reader, keys);

    const bool passed =
        result.success &&
        result.format == FileFormat::Pfs0 &&
        result.file_size == package.size() &&
        result.inspected_count == 1 &&
        result.valid_count == 0 &&
        result.invalid_count == 1 &&
        result.files.size() == 1 &&
        result.files[0].file_name == "bad.nca" &&
        result.files[0].partition_name.empty() &&
        !result.files[0].inspection.success;

    if (!passed) {
        std::cout << "NSP: success=" << result.success
                  << " format=" << FormatName(result.format)
                  << " inspected=" << result.inspected_count
                  << " valid=" << result.valid_count
                  << " invalid=" << result.invalid_count
                  << " error=" << result.error << '\n';
    }

    reader.Close();
    keys.Clear();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "carga unificada NSP -> NCA\n";

    return passed;
}

bool RunXciDispatchTest() {
    std::vector<std::uint8_t> data(0x204, 0);
    std::memcpy(data.data() + 0x100, "HEAD", 4);

    const char* path = "nexora_game_loader_dispatch.xci";

    if (!WriteFile(path, data)) {
        return false;
    }

    KeyManager keys;
    FileReader reader;

    if (!WriteKeys() || !keys.Load(KeysPath) || !reader.Open(path)) {
        std::remove(path);
        return false;
    }

    const GameLoadResult result = LoadGame(reader, keys);

    const bool passed =
        !result.success &&
        result.format == FileFormat::Xci &&
        !result.error.empty();

    reader.Close();
    keys.Clear();
    std::remove(path);

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "deteccion y despacho XCI\n";

    return passed;
}

bool RunUnsupportedFormatTest() {
    const char* path = "nexora_game_loader_unsupported.zip";
    const std::vector<std::uint8_t> data = {
        'P', 'K', 3, 4, 0, 0, 0, 0
    };

    if (!WriteFile(path, data)) {
        return false;
    }

    KeyManager keys;
    FileReader reader;

    if (!reader.Open(path)) {
        std::remove(path);
        return false;
    }

    const GameLoadResult result = LoadGame(reader, keys);

    const bool passed =
        !result.success &&
        result.format == FileFormat::Zip &&
        !result.error.empty();

    reader.Close();
    std::remove(path);

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de formato no soportado\n";

    return passed;
}

bool RunMissingKeyTest() {
    const auto package = MakePackage();

    if (!WriteFile(PackagePath, package)) {
        return false;
    }

    KeyManager keys;
    FileReader reader;

    if (!reader.Open(PackagePath)) {
        return false;
    }

    const GameLoadResult result = LoadGame(reader, keys);

    const bool passed =
        !result.success &&
        result.format == FileFormat::Pfs0 &&
        !result.error.empty() &&
        result.files.empty();

    reader.Close();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de clave ausente\n";

    return passed;
}

bool RunClosedReaderTest() {
    FileReader reader;
    KeyManager keys;

    const GameLoadResult result = LoadGame(reader, keys);

    const bool passed =
        !result.success &&
        result.format == FileFormat::Unknown &&
        !result.error.empty();

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de lector cerrado\n";

    return passed;
}

}

int main() {
    const bool passed =
        RunNspIntegrationTest() &&
        RunXciDispatchTest() &&
        RunUnsupportedFormatTest() &&
        RunMissingKeyTest() &&
        RunClosedReaderTest();

    std::remove(PackagePath);
    std::remove(KeysPath);

    if (!passed) {
        return 1;
    }

    std::cout << "NEXORA GAME LOADER: todas las pruebas superadas\n";
    return 0;
}
