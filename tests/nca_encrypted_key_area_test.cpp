#include "loader/nca_encrypted_key_area.h"

#include <array>
#include <cstdint>
#include <iostream>

using namespace Nexora::Loader;

namespace {

bool Check(const char* name, bool passed) {
    std::cout << (passed ? "OK: " : "FALLO: ")
              << name << '\n';
    return passed;
}

bool TestExtraction() {
    std::array<std::uint8_t, 0xC00> header{};

    for (std::size_t i = 0; i < NcaEncryptedKeyAreaSize; ++i) {
        header[NcaEncryptedKeyAreaOffset + i] =
            static_cast<std::uint8_t>((i * 17 + 3) & 0xFF);
    }

    const auto result = ParseNcaEncryptedKeyArea(
        header.data(),
        header.size()
    );

    if (!result.success || result.info.all_zero) {
        return false;
    }

    for (std::size_t i = 0; i < NcaEncryptedKeyAreaSize; ++i) {
        if (result.info.bytes[i] !=
            header[NcaEncryptedKeyAreaOffset + i]) {
            return false;
        }
    }

    return true;
}

bool TestExactMinimumSize() {
    std::array<std::uint8_t, NcaEncryptedKeyAreaEnd> header{};

    for (std::size_t i = 0; i < NcaEncryptedKeyAreaSize; ++i) {
        header[NcaEncryptedKeyAreaOffset + i] =
            static_cast<std::uint8_t>(i + 1);
    }

    const auto result = ParseNcaEncryptedKeyArea(
        header.data(),
        header.size()
    );

    return result.success && !result.info.all_zero;
}

bool TestAllZeroArea() {
    std::array<std::uint8_t, 0xC00> header{};

    const auto result = ParseNcaEncryptedKeyArea(
        header.data(),
        header.size()
    );

    return result.success && result.info.all_zero;
}

bool TestNullHeader() {
    const auto result = ParseNcaEncryptedKeyArea(nullptr, 0xC00);

    return !result.success && !result.error.empty();
}

bool TestShortHeader() {
    std::array<std::uint8_t, 0xC00> header{};

    const auto result = ParseNcaEncryptedKeyArea(
        header.data(),
        NcaEncryptedKeyAreaEnd - 1
    );

    return !result.success && !result.error.empty();
}

bool TestHeaderEndingBeforeArea() {
    std::array<std::uint8_t, 0xC00> header{};

    const auto result = ParseNcaEncryptedKeyArea(
        header.data(),
        NcaEncryptedKeyAreaOffset
    );

    return !result.success;
}

} // namespace

int main() {
    bool passed = true;

    passed &= Check("extraccion exacta de 0x40 bytes", TestExtraction());
    passed &= Check("acepta tamaño minimo 0x340", TestExactMinimumSize());
    passed &= Check("identifica area completamente nula", TestAllZeroArea());
    passed &= Check("rechaza puntero nulo", TestNullHeader());
    passed &= Check("rechaza cabecera demasiado corta", TestShortHeader());
    passed &= Check("rechaza cabecera sin area de claves", TestHeaderEndingBeforeArea());

    if (!passed) {
        std::cout << "NCA ENCRYPTED KEY AREA: PRUEBAS FALLIDAS\n";
        return 1;
    }

    std::cout << "NCA ENCRYPTED KEY AREA: PRUEBAS SUPERADAS\n";
    return 0;
}
