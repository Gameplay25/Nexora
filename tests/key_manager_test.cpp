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

bool Report(bool passed, const char* name) {
    std::cout << (passed ? "OK: " : "FALLO: ")
              << name << '\n';
    return passed;
}

bool TestHeaderKey(KeyManager& manager) {
    const bool written = WriteKeyFile(
        "header_key = " + std::string(64, 'A') + "\n"
    );

    if (!written) return false;

    const bool loaded = manager.Load(TestFile.string());
    const NcaHeaderKey* key = manager.GetHeaderKey();

    bool correct = loaded &&
                   manager.IsLoaded() &&
                   manager.HasHeaderKey() &&
                   key != nullptr;

    if (correct) {
        for (std::uint8_t byte : *key) {
            if (byte != 0xAA) {
                correct = false;
                break;
            }
        }
    }

    return Report(correct, "carga y lectura de header_key");
}

bool TestMultipleKeys(KeyManager& manager) {
    const bool written = WriteKeyFile(
        "header_key=" + std::string(64, 'A') + "\n" +
        "master_key_00=" + std::string(32, '1') + "\n" +
        "master_key_01=" + std::string(32, '2') + "\n" +
        "aes_kek_generation_source=" + std::string(32, '3') + "\n" +
        "aes_key_generation_source=" + std::string(32, '4') + "\n" +
        "nca_key_area_key_application_source=" +
            std::string(32, '5') + "\n"
    );

    if (!written) return false;

    const bool loaded = manager.Load(TestFile.string());

    const NcaAes128Key* master0 = manager.GetMasterKey(0);
    const NcaAes128Key* master1 = manager.GetMasterKey(1);
    const NcaAes128Key* source =
        manager.GetKey("aes_kek_generation_source");

    bool correct = loaded &&
                   manager.IsLoaded() &&
                   manager.HasHeaderKey() &&
                   manager.KeyCount() == 5 &&
                   master0 != nullptr &&
                   master1 != nullptr &&
                   source != nullptr;

    if (correct) {
        correct = (*master0)[0] == 0x11 &&
                  (*master1)[0] == 0x22 &&
                  (*source)[0] == 0x33;
    }

    return Report(correct, "carga simultanea de multiples claves");
}

bool TestWithoutHeaderKey(KeyManager& manager) {
    const bool written = WriteKeyFile(
        "master_key_02=" + std::string(32, 'B') + "\n"
    );

    if (!written) return false;

    const bool loaded = manager.Load(TestFile.string());

    const bool passed = loaded &&
                        manager.IsLoaded() &&
                        !manager.HasHeaderKey() &&
                        manager.GetHeaderKey() == nullptr &&
                        manager.GetMasterKey(2) != nullptr;

    return Report(passed, "carga de claves auxiliares sin header_key");
}

bool TestInvalidLength(KeyManager& manager) {
    WriteKeyFile(
        "header_key=" + std::string(62, 'A') + "\n"
    );

    const bool loaded = manager.Load(TestFile.string());

    return Report(
        !loaded && !manager.IsLoaded() &&
        manager.GetHeaderKey() == nullptr,
        "rechazo de longitud incorrecta"
    );
}

bool TestInvalidHex(KeyManager& manager) {
    std::string key(32, 'A');
    key[12] = 'Z';

    WriteKeyFile("master_key_03=" + key + "\n");

    const bool loaded = manager.Load(TestFile.string());

    return Report(
        !loaded && !manager.IsLoaded() &&
        !manager.HasKey("master_key_03"),
        "rechazo de hexadecimal invalido"
    );
}

bool TestDuplicateKey(KeyManager& manager) {
    WriteKeyFile(
        "master_key_00=" + std::string(32, 'A') + "\n" +
        "master_key_00=" + std::string(32, 'B') + "\n"
    );

    const bool loaded = manager.Load(TestFile.string());

    return Report(
        !loaded && !manager.IsLoaded(),
        "rechazo de claves duplicadas"
    );
}

bool TestDuplicateHeader(KeyManager& manager) {
    WriteKeyFile(
        "header_key=" + std::string(64, 'A') + "\n" +
        "header_key=" + std::string(64, 'B') + "\n"
    );

    const bool loaded = manager.Load(TestFile.string());

    return Report(
        !loaded && !manager.IsLoaded(),
        "rechazo de header_key duplicada"
    );
}

bool TestUnknownKeys(KeyManager& manager) {
    WriteKeyFile(
        "clave_desconocida=" + std::string(32, 'A') + "\n" +
        "master_key_04=" + std::string(32, 'C') + "\n"
    );

    const bool loaded = manager.Load(TestFile.string());

    return Report(
        loaded &&
        manager.IsLoaded() &&
        manager.GetMasterKey(4) != nullptr &&
        manager.KeyCount() == 1,
        "ignoracion de claves desconocidas"
    );
}

bool TestComments(KeyManager& manager) {
    WriteKeyFile(
        "# comentario\n"
        "; comentario de archivo\n"
        "master_key_05=" + std::string(32, 'D') +
            " # comentario final\n"
    );

    const bool loaded = manager.Load(TestFile.string());

    return Report(
        loaded && manager.GetMasterKey(5) != nullptr,
        "soporte de comentarios"
    );
}

bool TestClear(KeyManager& manager) {
    WriteKeyFile(
        "header_key=" + std::string(64, 'A') + "\n" +
        "master_key_00=" + std::string(32, 'B') + "\n"
    );

    if (!manager.Load(TestFile.string())) {
        return Report(false, "limpieza de claves");
    }

    manager.Clear();

    return Report(
        !manager.IsLoaded() &&
        !manager.HasHeaderKey() &&
        manager.GetHeaderKey() == nullptr &&
        manager.GetMasterKey(0) == nullptr &&
        manager.KeyCount() == 0,
        "limpieza de claves"
    );
}

bool TestMissingFile(KeyManager& manager) {
    const bool loaded = manager.Load(
        (TestFile.string() + ".missing")
    );

    return Report(
        !loaded && !manager.IsLoaded(),
        "rechazo de archivo inexistente"
    );
}

} // namespace

int main() {
    KeyManager manager;
    bool passed = true;

    passed &= TestHeaderKey(manager);
    passed &= TestMultipleKeys(manager);
    passed &= TestWithoutHeaderKey(manager);
    passed &= TestInvalidLength(manager);
    passed &= TestInvalidHex(manager);
    passed &= TestDuplicateKey(manager);
    passed &= TestDuplicateHeader(manager);
    passed &= TestUnknownKeys(manager);
    passed &= TestComments(manager);
    passed &= TestClear(manager);
    passed &= TestMissingFile(manager);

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
