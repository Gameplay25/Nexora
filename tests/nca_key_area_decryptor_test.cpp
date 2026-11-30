#include "loader/nca_key_area_decryptor.h"

#include <array>
#include <iostream>

using namespace Nexora::Loader;

namespace {

bool Report(bool passed, const char* name) {
    std::cout << (passed ? "PASS: " : "FAIL: ")
              << name << '\n';
    return passed;
}

NcaAes128Key MakeKey(const std::array<std::uint8_t, 16>& bytes) {
    return bytes;
}

bool TestFourNistBlocks() {
    const NcaAes128Key key = {
        0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c
    };

    NcaEncryptedKeyAreaInfo area;

    const std::array<NcaAes128Key, 4> ciphertexts = {{
        {{
            0x3a,0xd7,0x7b,0xb4,0x0d,0x7a,0x36,0x60,
            0xa8,0x9e,0xca,0xf3,0x24,0x66,0xef,0x97
        }},
        {{
            0xf5,0xd3,0xd5,0x85,0x03,0xb9,0x69,0x9d,
            0xe7,0x85,0x89,0x5a,0x96,0xfd,0xba,0xaf
        }},
        {{
            0x43,0xb1,0xcd,0x7f,0x59,0x8e,0xce,0x23,
            0x88,0x1b,0x00,0xe3,0xed,0x03,0x06,0x88
        }},
        {{
            0x7b,0x0c,0x78,0x5e,0x27,0xe8,0xad,0x3f,
            0x82,0x23,0x20,0x71,0x04,0x72,0x5d,0xd4
        }}
    }};

    const std::array<NcaAes128Key, 4> expected = {{
        {{
            0x6b,0xc1,0xbe,0xe2,0x2e,0x40,0x9f,0x96,
            0xe9,0x3d,0x7e,0x11,0x73,0x93,0x17,0x2a
        }},
        {{
            0xae,0x2d,0x8a,0x57,0x1e,0x03,0xac,0x9c,
            0x9e,0xb7,0x6f,0xac,0x45,0xaf,0x8e,0x51
        }},
        {{
            0x30,0xc8,0x1c,0x46,0xa3,0x5c,0xe4,0x11,
            0xe5,0xfb,0xc1,0x19,0x1a,0x0a,0x52,0xef
        }},
        {{
            0xf6,0x9f,0x24,0x45,0xdf,0x4f,0x9b,0x17,
            0xad,0x2b,0x41,0x7b,0xe6,0x6c,0x37,0x10
        }}
    }};

    for (std::size_t block = 0; block < 4; ++block) {
        for (std::size_t byte = 0; byte < 16; ++byte) {
            area.bytes[block * 16 + byte] =
                ciphertexts[block][byte];
        }
    }

    area.all_zero = false;

    const auto result = DecryptNcaKeyArea(area, key);

    bool matches = result.success;

    for (std::size_t i = 0; i < 4 && matches; ++i) {
        matches = result.keys[i] == expected[i];
    }

    return Report(
        matches,
        "cuatro bloques NIST descifrados y orden preservado"
    );
}

bool TestEmptyAreaRejected() {
    NcaEncryptedKeyAreaInfo area;
    area.bytes.fill(0);
    area.all_zero = true;

    const NcaAes128Key key = {};

    const auto result = DecryptNcaKeyArea(area, key);

    bool output_zero = true;

    for (const auto& block : result.keys) {
        for (std::uint8_t byte : block) {
            output_zero = output_zero && byte == 0;
        }
    }

    return Report(
        !result.success &&
        !result.error.empty() &&
        output_zero,
        "area completamente nula rechazada"
    );
}

bool TestNonEmptyAreaDoesNotTrustFlag() {
    NcaEncryptedKeyAreaInfo area;
    area.bytes.fill(0);
    area.bytes[0] = 0x01;
    area.all_zero = true;

    const NcaAes128Key key = {
        0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c
    };

    const auto result = DecryptNcaKeyArea(area, key);

    return Report(
        result.success,
        "validacion basada en bytes y no en flag informativo"
    );
}

} // namespace

int main() {
    bool passed = true;

    passed &= TestFourNistBlocks();
    passed &= TestEmptyAreaRejected();
    passed &= TestNonEmptyAreaDoesNotTrustFlag();

    std::cout << (passed
        ? "NCA KEY AREA DECRYPTOR: TODAS LAS PRUEBAS SUPERADAS\n"
        : "NCA KEY AREA DECRYPTOR: PRUEBAS FALLIDAS\n");

    return passed ? 0 : 1;
}
