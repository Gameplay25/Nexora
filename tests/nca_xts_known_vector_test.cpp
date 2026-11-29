#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>

#include <openssl/evp.h>

int main() {
    std::array<std::uint8_t, 32> key{};

    for (std::size_t i = 0; i < 16; ++i) {
        key[i] = 0x11;
        key[i + 16] = 0x22;
    }

    std::array<std::uint8_t, 16> tweak{};
    tweak.fill(0x00);

    for (std::size_t i = 0; i < 5; ++i) {
        tweak[i] = 0x33;
    }

    std::array<std::uint8_t, 32> plaintext{};
    plaintext.fill(0x44);

    const std::array<std::uint8_t, 32> expected = {
        0xc4, 0x54, 0x18, 0x5e, 0x6a, 0x16, 0x93, 0x6e,
        0x39, 0x33, 0x40, 0x38, 0xac, 0xef, 0x83, 0x8b,
        0xfb, 0x18, 0x6f, 0xff, 0x74, 0x80, 0xad, 0xc4,
        0x28, 0x93, 0x82, 0xec, 0xd6, 0xd3, 0x94, 0xf0
    };

    std::array<std::uint8_t, 64> output{};

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

    if (!ctx) {
        std::cout << "ERROR: no se pudo crear contexto\n";
        return 1;
    }

    int output_size = 0;
    int final_size = 0;

    bool success =
        EVP_EncryptInit_ex(
            ctx, EVP_aes_128_xts(), nullptr,
            key.data(), tweak.data()) == 1;

    success = success &&
        EVP_CIPHER_CTX_set_padding(ctx, 0) == 1;

    success = success &&
        EVP_EncryptUpdate(
            ctx, output.data(), &output_size,
            plaintext.data(),
            static_cast<int>(plaintext.size())) == 1;

    success = success &&
        EVP_EncryptFinal_ex(
            ctx, output.data() + output_size,
            &final_size) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!success ||
        output_size + final_size != 32 ||
        std::memcmp(output.data(), expected.data(), 32) != 0) {
        std::cout << "FALLO: vector IEEE AES-XTS\n";
        return 1;
    }

    std::cout << "OK: vector independiente IEEE AES-XTS\n";
    std::cout << "AES-XTS: VALIDACION SUPERADA\n";

    return 0;
}
