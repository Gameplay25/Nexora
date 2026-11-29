#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>

#include <openssl/evp.h>

int main() {
    const std::array<std::uint8_t, 32> key = {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F
    };

    const std::array<std::uint8_t, 16> tweak = {
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 1
    };

    std::array<std::uint8_t, 32> plaintext{};

    for (std::size_t i = 0; i < plaintext.size(); ++i) {
        plaintext[i] = static_cast<std::uint8_t>(i * 7 + 3);
    }

    const std::array<std::uint8_t, 32> expected = {
        0x6A, 0x06, 0x99, 0x2F, 0x80, 0x2B, 0x9B, 0xC9,
        0xC6, 0x20, 0xC0, 0xC8, 0xA9, 0x11, 0x1D, 0xBA,
        0x3B, 0x01, 0x11, 0x30, 0xDE, 0x74, 0x7E, 0x13,
        0xE5, 0x4A, 0xAC, 0x97, 0x31, 0x7B, 0x83, 0xB6
    };

    std::array<std::uint8_t, 64> output{};

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

    if (!ctx) {
        return 1;
    }

    int out_size = 0;
    int final_size = 0;

    bool success =
        EVP_EncryptInit_ex(
            ctx, EVP_aes_128_xts(), nullptr,
            key.data(), tweak.data()) == 1;

    success = success &&
        EVP_CIPHER_CTX_set_padding(ctx, 0) == 1;

    success = success &&
        EVP_EncryptUpdate(
            ctx, output.data(), &out_size,
            plaintext.data(), 32) == 1;

    success = success &&
        EVP_EncryptFinal_ex(
            ctx, output.data() + out_size,
            &final_size) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!success || out_size + final_size != 32 ||
        std::memcmp(output.data(), expected.data(), 32) != 0) {
        std::cout << "FALLO: tweak Nintendo AES-XTS\n";
        return 1;
    }

    std::cout << "OK: vector independiente con tweak big-endian\n";
    std::cout << "NINTENDO TWEAK: VALIDACION SUPERADA\n";
    return 0;
}
