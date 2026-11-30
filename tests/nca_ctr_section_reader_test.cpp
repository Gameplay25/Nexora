#include "loader/nca_ctr_section_reader.h"

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

int failures = 0;

void Check(bool condition, const char* name) {
    if (condition) {
        std::cout << "PASS: " << name << '\n';
    } else {
        std::cout << "FAIL: " << name << '\n';
        ++failures;
    }
}

bool Encrypt(
    const std::vector<std::uint8_t>& plain,
    const std::array<std::uint8_t, 16>& key,
    const std::array<std::uint8_t, 16>& counter,
    std::vector<std::uint8_t>& encrypted
) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx)
        return false;

    encrypted.assign(plain.size() + 16, 0);

    int out1 = 0;
    int out2 = 0;

    const bool ok =
        EVP_EncryptInit_ex(
            ctx, EVP_aes_128_ctr(), nullptr,
            key.data(), counter.data()) == 1 &&
        EVP_EncryptUpdate(
            ctx, encrypted.data(), &out1,
            plain.data(), static_cast<int>(plain.size())) == 1 &&
        EVP_EncryptFinal_ex(
            ctx, encrypted.data() + out1, &out2) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!ok)
        return false;

    encrypted.resize(static_cast<std::size_t>(out1 + out2));
    return encrypted.size() == plain.size();
}

} // namespace

int main() {
    constexpr std::uint64_t section_offset = 0x4000;
    constexpr std::size_t payload_size = 48 * 1024;

    std::array<std::uint8_t, 16> key{};
    for (std::size_t i = 0; i < key.size(); ++i)
        key[i] = static_cast<std::uint8_t>(i * 7 + 3);

    const std::array<std::uint8_t, 8> section_ctr{
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08
    };

    std::array<std::uint8_t, 16> counter{};
    Check(
        BuildNcaCtrCounter(section_ctr, section_offset, counter),
        "build NCA CTR counter"
    );

    const std::array<std::uint8_t, 16> expected{
        0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00
    };
    Check(counter == expected, "reversed section CTR and block offset");

    std::array<std::uint8_t, 16> maximum_counter{};
    Check(
        BuildNcaCtrCounter(section_ctr, UINT64_MAX, maximum_counter),
        "maximum 64-bit offset accepted"
    );

    std::vector<std::uint8_t> plain(payload_size);
    for (std::size_t i = 0; i < plain.size(); ++i)
        plain[i] = static_cast<std::uint8_t>((i * 29 + 11) & 0xFF);

    std::vector<std::uint8_t> encrypted;
    Check(
        Encrypt(plain, key, counter, encrypted),
        "prepare encrypted fixture"
    );

    const char* home = std::getenv("HOME");
    if (!home) {
        std::cerr << "HOME is not set\n";
        return 2;
    }

    const std::string path =
        std::string(home) + "/nexora_nca_ctr_test.bin";

    bool wrote = false;
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (file) {
            std::vector<std::uint8_t> prefix(section_offset, 0);
            file.write(
                reinterpret_cast<const char*>(prefix.data()),
                static_cast<std::streamsize>(prefix.size())
            );
            file.write(
                reinterpret_cast<const char*>(encrypted.data()),
                static_cast<std::streamsize>(encrypted.size())
            );
            wrote = file.good();
        }
    }
    Check(wrote, "write encrypted NCA fixture");

    FileReader file;
    Check(file.Open(path), "open fixture");

    NcaSection section_info{};
    section_info.offset = section_offset;
    section_info.size = encrypted.size();
    section_info.present = true;

    NcaSectionReader section;
    Check(
        section.Open(
            file,
            0,
            file.Size(),
            section_info,
            2
        ),
        "open section with index"
    );
    Check(section.SectionIndex() == 2, "preserve section index");
    Check(
        section.NcaOffsetInNca() == section_offset,
        "preserve NCA-relative section offset"
    );

    // Construir una cabecera NCA descifrada completa.
    // El inspector verificará el SHA-256 real del FS Header.
    std::array<std::uint8_t, NcaFsHeaderSize> raw_fs_header{};
    raw_fs_header[0] = 2; // Version 2
    raw_fs_header[2] = 0; // RomFS
    raw_fs_header[3] = 3; // HierarchicalIntegrity
    raw_fs_header[4] = 3; // AES-CTR normal
    raw_fs_header[5] = 1; // Integrity metadata

    std::copy(
        section_ctr.begin(),
        section_ctr.end(),
        raw_fs_header.begin() + 0x140
    );

    NcaHeaderBuffer decrypted_header{};
    constexpr std::size_t fs_header_offset = 0x400 + 2 * 0x200;
    constexpr std::size_t fs_hash_offset = 0x280 + 2 * 0x20;

    std::copy(
        raw_fs_header.begin(),
        raw_fs_header.end(),
        decrypted_header.begin() + fs_header_offset
    );

    unsigned int digest_size = 0;
    const bool hash_created =
        EVP_Digest(
            raw_fs_header.data(),
            raw_fs_header.size(),
            decrypted_header.data() + fs_hash_offset,
            &digest_size,
            EVP_sha256(),
            nullptr
        ) == 1 &&
        digest_size == 32;

    Check(hash_created, "create real FS Header SHA-256");

    NcaInfo nca_info{};
    nca_info.sections[2].present = true;
    nca_info.sections[2].offset = section_offset;
    nca_info.sections[2].size = encrypted.size();

    auto inspected_headers = InspectNcaFsHeaders(
        decrypted_header,
        nca_info
    );

    Check(inspected_headers.success, "inspect decrypted NCA FS Headers");
    Check(
        inspected_headers.entries.size() == 1,
        "inspector returns the present section only"
    );

    if (!hash_created || inspected_headers.entries.size() != 1) {
        std::cerr << "No se puede continuar: fallo la preparación del FS Header\n";
        return 3;
    }

    const NcaFsHeaderEntryInspection fs_header =
        inspected_headers.entries.front();

    Check(fs_header.section_index == 2, "inspector preserves section index");
    Check(fs_header.hash_valid, "inspector verifies actual FS Header SHA-256");
    Check(fs_header.header.valid, "parse FS Header for CTR integration");
    Check(fs_header.header.info.supported, "FS Header supported");
    Check(
        fs_header.header.info.section_ctr == section_ctr,
        "FS Header carries original section CTR"
    );

    NcaCtrSectionReader decrypted;

    auto bad_index = fs_header;
    bad_index.section_index = 1;
    Check(
        !decrypted.Open(section, section_info, bad_index, key),
        "reject mismatched FS Header section index"
    );

    auto corrupted_header = decrypted_header;
    corrupted_header[fs_hash_offset] ^= 0x80;

    const auto corrupted_inspection = InspectNcaFsHeaders(
        corrupted_header,
        nca_info
    );

    Check(
        corrupted_inspection.entries.size() == 1 &&
        !corrupted_inspection.entries.front().hash_valid,
        "inspector detects corrupted FS Header SHA-256"
    );

    if (corrupted_inspection.entries.size() == 1) {
        Check(
            !decrypted.Open(
                section,
                section_info,
                corrupted_inspection.entries.front(),
                key
            ),
            "reject FS Header with independently invalid hash"
        );
    } else {
        Check(false, "reject FS Header with independently invalid hash");
    }

    auto ctr_ex_header = fs_header;
    ctr_ex_header.header.info.encryption_type =
        NcaFsEncryptionType::AesCtrEx;
    Check(
        !decrypted.Open(section, section_info, ctr_ex_header, key),
        "reject AES-CTR-Ex"
    );

    auto wrong_offset_section = section_info;
    wrong_offset_section.offset += 0x10;
    Check(
        !decrypted.Open(
            section,
            wrong_offset_section,
            fs_header,
            key
        ),
        "reject mismatched NCA-relative offset"
    );

    auto wrong_size_section = section_info;
    wrong_size_section.size -= 0x10;
    Check(
        !decrypted.Open(
            section,
            wrong_size_section,
            fs_header,
            key
        ),
        "reject mismatched section size"
    );

    Check(
        decrypted.Open(section, section_info, fs_header, key),
        "open validated NCA CTR reader"
    );
    Check(decrypted.Size() == payload_size, "section size");

    std::array<std::uint8_t, 777> sample{};
    Check(
        decrypted.Read(1234, sample.data(), sample.size()),
        "random access read"
    );
    Check(
        std::equal(sample.begin(), sample.end(), plain.begin() + 1234),
        "random access plaintext matches"
    );

    std::array<std::uint8_t, 16> tail{};
    Check(
        decrypted.Read(
            payload_size - tail.size(),
            tail.data(),
            tail.size()
        ),
        "read final bytes"
    );
    Check(
        std::equal(tail.begin(), tail.end(), plain.end() - tail.size()),
        "final bytes match"
    );

    std::array<std::uint8_t, 32> unchanged{};
    unchanged.fill(0xA5);
    const auto before = unchanged;

    Check(
        !decrypted.Read(
            0,
            unchanged.data(),
            NcaCtrMaxReadSize + 1
        ),
        "reject oversized read"
    );
    Check(
        unchanged == before,
        "oversized read leaves destination intact"
    );

    Check(
        !decrypted.Read(payload_size, unchanged.data(), 1),
        "reject out-of-range read"
    );
    Check(
        unchanged == before,
        "out-of-range read leaves destination intact"
    );

    decrypted.Close();
    section.Close();
    file.Close();
    std::remove(path.c_str());

    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
