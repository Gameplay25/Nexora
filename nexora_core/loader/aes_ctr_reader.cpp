#include "loader/aes_ctr_reader.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <climits>
#include <cstring>
#include <limits>

namespace Nexora::Loader {

namespace {

constexpr std::size_t AesCtrBlockSize = 16;
constexpr std::size_t AesCtrBufferSize = 16 * 1024;

}

AesCtrReader::~AesCtrReader() {
    Close();
}

bool AesCtrReader::AddCounterBlocks(
    std::array<std::uint8_t, AesCtrCounterSize>& counter,
    std::uint64_t blocks
) {
    std::uint64_t carry = blocks;

    for (std::size_t i = counter.size(); i > 0 && carry > 0; --i) {
        const std::uint64_t sum =
            static_cast<std::uint64_t>(counter[i - 1]) +
            (carry & 0xFF);

        counter[i - 1] =
            static_cast<std::uint8_t>(sum & 0xFF);

        carry = (carry >> 8) + (sum >> 8);
    }

    return carry == 0;
}

bool AesCtrReader::Open(
    NcaSectionReader& section,
    std::uint64_t section_offset,
    std::uint64_t section_size,
    const std::array<std::uint8_t, AesCtrKeySize>& key,
    const std::array<std::uint8_t, AesCtrCounterSize>& counter
) {
    Close();

    if (!section.IsOpen())
        return false;

    if (section_offset > section.Size() ||
        section_size > section.Size() - section_offset) {
        return false;
    }

    section_ = &section;
    section_offset_ = section_offset;
    size_ = section_size;

    key_ = key;
    counter_ = counter;

    return true;
}

void AesCtrReader::Close() {
    OPENSSL_cleanse(key_.data(), key_.size());
    OPENSSL_cleanse(counter_.data(), counter_.size());

    section_ = nullptr;
    section_offset_ = 0;
    size_ = 0;
}

bool AesCtrReader::IsOpen() const {
    return section_ != nullptr && section_->IsOpen();
}

std::uint64_t AesCtrReader::Size() const {
    return IsOpen() ? size_ : 0;
}

bool AesCtrReader::Read(
    std::uint64_t offset,
    std::uint8_t* destination,
    std::size_t length
) const {
    if (!IsOpen())
        return false;

    if (offset > size_ ||
        static_cast<std::uint64_t>(length) > size_ - offset) {
        return false;
    }

    if (length == 0)
        return true;

    if (destination == nullptr)
        return false;

    const std::uint64_t block_index =
        offset / AesCtrBlockSize;

    const std::size_t block_skip =
        static_cast<std::size_t>(offset % AesCtrBlockSize);

    auto counter = counter_;

    if (!AddCounterBlocks(counter, block_index))
        return false;

    EVP_CIPHER_CTX* context = EVP_CIPHER_CTX_new();

    if (context == nullptr)
        return false;

    bool success = false;

    std::array<std::uint8_t, AesCtrBufferSize> input{};
    std::array<std::uint8_t, AesCtrBufferSize> output{};
    std::array<std::uint8_t, AesCtrBlockSize> discard{};
    std::array<std::uint8_t, AesCtrBlockSize> zeros{};

    do {
        if (EVP_EncryptInit_ex(
                context,
                EVP_aes_128_ctr(),
                nullptr,
                key_.data(),
                counter.data()) != 1) {
            break;
        }

        if (block_skip != 0) {
            int discarded = 0;

            if (EVP_EncryptUpdate(
                    context,
                    discard.data(),
                    &discarded,
                    zeros.data(),
                    static_cast<int>(block_skip)) != 1) {
                break;
            }

            if (discarded != static_cast<int>(block_skip))
                break;
        }

        std::size_t completed = 0;

        while (completed < length) {
            const std::size_t chunk =
                std::min(AesCtrBufferSize, length - completed);

            if (chunk > static_cast<std::size_t>(INT_MAX))
                break;

            if (!section_->Read(
                    section_offset_ + offset + completed,
                    input.data(),
                    chunk)) {
                break;
            }

            int produced = 0;

            if (EVP_EncryptUpdate(
                    context,
                    output.data(),
                    &produced,
                    input.data(),
                    static_cast<int>(chunk)) != 1) {
                break;
            }

            if (produced != static_cast<int>(chunk))
                break;

            std::memcpy(
                destination + completed,
                output.data(),
                chunk
            );

            completed += chunk;
        }

        if (completed != length)
            break;

        std::array<std::uint8_t, EVP_MAX_BLOCK_LENGTH> final_buffer{};
        int final_size = 0;

        if (EVP_EncryptFinal_ex(
                context,
                final_buffer.data(),
                &final_size) != 1) {
            break;
        }

        if (final_size != 0)
            break;

        success = true;

    } while (false);

    OPENSSL_cleanse(input.data(), input.size());
    OPENSSL_cleanse(output.data(), output.size());
    OPENSSL_cleanse(discard.data(), discard.size());
    OPENSSL_cleanse(zeros.data(), zeros.size());
    OPENSSL_cleanse(counter.data(), counter.size());

    EVP_CIPHER_CTX_free(context);

    return success;
}

}
