#include "aes128_ecb.h"

#include <memory>

#include <openssl/crypto.h>
#include <openssl/evp.h>

namespace Nexora::Loader {
namespace {

using EvpContext =
    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;

bool TransformBlock(
    const NcaAes128Key& key,
    const Aes128EcbBlock& input,
    Aes128EcbBlock& output,
    bool encrypt
) {
    EvpContext context(
        EVP_CIPHER_CTX_new(),
        EVP_CIPHER_CTX_free
    );

    if (!context) {
        return false;
    }

    Aes128EcbBlock candidate{};
    std::uint8_t final_buffer[EVP_MAX_BLOCK_LENGTH]{};

    const EVP_CIPHER* cipher = EVP_aes_128_ecb();

    bool success = false;

    const int initialized = encrypt
        ? EVP_EncryptInit_ex(
            context.get(), cipher, nullptr, key.data(), nullptr)
        : EVP_DecryptInit_ex(
            context.get(), cipher, nullptr, key.data(), nullptr);

    if (initialized == 1 &&
        EVP_CIPHER_CTX_set_padding(context.get(), 0) == 1) {

        int update_size = 0;
        int final_size = 0;

        const int updated = encrypt
            ? EVP_EncryptUpdate(
                context.get(),
                candidate.data(),
                &update_size,
                input.data(),
                static_cast<int>(input.size()))
            : EVP_DecryptUpdate(
                context.get(),
                candidate.data(),
                &update_size,
                input.data(),
                static_cast<int>(input.size()));

        if (updated == 1) {
            const int finalized = encrypt
                ? EVP_EncryptFinal_ex(
                    context.get(),
                    final_buffer,
                    &final_size)
                : EVP_DecryptFinal_ex(
                    context.get(),
                    final_buffer,
                    &final_size);

            if (finalized == 1 &&
                update_size == static_cast<int>(candidate.size()) &&
                final_size == 0) {
                success = true;
            }
        }
    }

    if (success) {
        output = candidate;
    }

    OPENSSL_cleanse(candidate.data(), candidate.size());
    OPENSSL_cleanse(final_buffer, sizeof(final_buffer));

    return success;
}

} // namespace

bool Aes128EcbEncryptBlock(
    const NcaAes128Key& key,
    const Aes128EcbBlock& input,
    Aes128EcbBlock& output
) {
    return TransformBlock(key, input, output, true);
}

bool Aes128EcbDecryptBlock(
    const NcaAes128Key& key,
    const Aes128EcbBlock& input,
    Aes128EcbBlock& output
) {
    return TransformBlock(key, input, output, false);
}

} // namespace Nexora::Loader
