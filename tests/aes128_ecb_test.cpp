#include "loader/aes128_ecb.h"

#include <array>
#include <cstdint>
#include <iostream>

using namespace Nexora::Loader;

namespace {

bool Equal(
    const Aes128EcbBlock& left,
    const Aes128EcbBlock& right
) {
    return left == right;
}

bool Report(bool passed, const char* name) {
    std::cout << (passed ? "PASS: " : "FAIL: ")
              << name << '\n';
    return passed;
}

bool TestNistVectorOne() {
    const NcaAes128Key key = {
        0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c
    };

    const Aes128EcbBlock plaintext = {
        0x6b,0xc1,0xbe,0xe2,0x2e,0x40,0x9f,0x96,
        0xe9,0x3d,0x7e,0x11,0x73,0x93,0x17,0x2a
    };

    const Aes128EcbBlock expected = {
        0x3a,0xd7,0x7b,0xb4,0x0d,0x7a,0x36,0x60,
        0xa8,0x9e,0xca,0xf3,0x24,0x66,0xef,0x97
    };

    Aes128EcbBlock encrypted{};

    const bool encrypted_ok =
        Aes128EcbEncryptBlock(key, plaintext, encrypted);

    const bool encryption_matches =
        encrypted_ok && Equal(encrypted, expected);

    Aes128EcbBlock decrypted{};

    const bool decrypted_ok =
        Aes128EcbDecryptBlock(key, encrypted, decrypted);

    const bool decryption_matches =
        decrypted_ok && Equal(decrypted, plaintext);

    return Report(
        encryption_matches && decryption_matches,
        "NIST SP 800-38A vector 1: cifrado y descifrado"
    );
}

bool TestNistVectorTwo() {
    const NcaAes128Key key = {
        0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c
    };

    const Aes128EcbBlock plaintext = {
        0xae,0x2d,0x8a,0x57,0x1e,0x03,0xac,0x9c,
        0x9e,0xb7,0x6f,0xac,0x45,0xaf,0x8e,0x51
    };

    const Aes128EcbBlock expected = {
        0xf5,0xd3,0xd5,0x85,0x03,0xb9,0x69,0x9d,
        0xe7,0x85,0x89,0x5a,0x96,0xfd,0xba,0xaf
    };

    Aes128EcbBlock encrypted{};

    const bool encrypted_ok =
        Aes128EcbEncryptBlock(key, plaintext, encrypted);

    Aes128EcbBlock decrypted{};

    const bool decrypted_ok =
        encrypted_ok &&
        Aes128EcbDecryptBlock(key, expected, decrypted);

    return Report(
        encrypted_ok &&
        Equal(encrypted, expected) &&
        decrypted_ok &&
        Equal(decrypted, plaintext),
        "NIST SP 800-38A vector 2"
    );
}

bool TestInPlaceOperation() {
    const NcaAes128Key key = {
        0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,
        0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f
    };

    Aes128EcbBlock block = {
        0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,
        0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff
    };

    const Aes128EcbBlock original = block;

    const bool encrypted =
        Aes128EcbEncryptBlock(key, block, block);

    const bool decrypted =
        encrypted &&
        Aes128EcbDecryptBlock(key, block, block);

    return Report(
        decrypted && Equal(block, original),
        "operacion in-place segura"
    );
}

} // namespace

int main() {
    bool passed = true;

    passed &= TestNistVectorOne();
    passed &= TestNistVectorTwo();
    passed &= TestInPlaceOperation();

    std::cout << (passed
        ? "AES-128-ECB: TODAS LAS PRUEBAS SUPERADAS\n"
        : "AES-128-ECB: PRUEBAS FALLIDAS\n");

    return passed ? 0 : 1;
}
