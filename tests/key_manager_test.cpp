#include "loader/key_manager.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace Nexora::Loader;

namespace {

const std::filesystem::path TestFile =
    std::filesystem::temp_directory_path() /
    "nexora_key_manager_test.keys";

bool WriteKeyFile(const std::string& content) {
    std::ofstream file(TestFile, std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    file << content;
    return file.good();
}

bool RunValidKeyTest(KeyManager& manager) {
    const std::string key(64, 'A');

    if (!WriteKeyFile("header_key = " + key + "\n")) {
        return false;
    }

    const bool loaded = manager.Load(TestFile.string());

    const NcaHeaderKey* result = manager.GetHeaderKey();

    bool correct = loaded && manager.IsLoaded() && result != nullptr;

    if (correct) {
        for (std::uint8_t byte : *result) {
            if (byte != 0xAA) {
                correct = false;
                break;
            }
        }
    }

    std::cout << (correct ? "OK: " : "FALLO: ")
              << "carga de clave valida\n";

    return correct;
}

bool RunInvalidLengthTest(KeyManager& manager) {
    WriteKeyFile("header_key=" + std::string(62, 'A') + "\n");

    const bool loaded = manager.Load(TestFile.string());

    const bool passed =
        !loaded &&
        !manager.IsLoaded() &&
        manager.GetHeaderKey() == nullptr;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de longitud incorrecta\n";

    return passed;
}

bool RunInvalidHexTest(KeyManager& manager) {
    std::string key(64, 'A');
    key[20] = 'Z';

    WriteKeyFile("header_key=" + key + "\n");

    const bool loaded = manager.Load(TestFile.string());

    const bool passed =
        !loaded &&
        !manager.IsLoaded() &&
        manager.GetHeaderKey() == nullptr;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de hexadecimal invalido\n";

    return passed;
}

bool RunMissingKeyTest(KeyManager& manager) {
    WriteKeyFile("other_key=" + std::string(64, 'A') + "\n");

    const bool loaded = manager.Load(TestFile.string());

    const bool passed =
        !loaded &&
        !manager.IsLoaded() &&
        manager.GetHeaderKey() == nullptr;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "rechazo de clave ausente\n";

    return passed;
}

bool RunClearTest(KeyManager& manager) {
    WriteKeyFile("header_key=" + std::string(64, 'A') + "\n");

    if (!manager.Load(TestFile.string())) {
        return false;
    }

    manager.Clear();

    const bool passed =
        !manager.IsLoaded() &&
        manager.GetHeaderKey() == nullptr;

    std::cout << (passed ? "OK: " : "FALLO: ")
              << "limpieza de claves\n";

    return passed;
}

} // namespace

int main() {
    KeyManager manager;
    bool passed = true;

    passed &= RunValidKeyTest(manager);
    passed &= RunInvalidLengthTest(manager);
    passed &= RunInvalidHexTest(manager);
    passed &= RunMissingKeyTest(manager);
    passed &= RunClearTest(manager);

    manager.Clear();

    std::error_code error;
    std::filesystem::remove(TestFile, error);

    if (error) {
        std::cout << "AVISO: no se pudo eliminar el archivo temporal\n";
        passed = false;
    }

    std::cout << (passed
        ? "KEY MANAGER: PRUEBAS SUPERADAS\n"
        : "KEY MANAGER: PRUEBAS FALLIDAS\n");

    return passed ? 0 : 1;
}
