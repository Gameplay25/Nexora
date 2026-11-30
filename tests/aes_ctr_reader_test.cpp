#include "loader/aes_ctr_reader.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_aes_ctr_test.bin";

int failures = 0;

void Check(bool condition, const char* name) {
    if (condition) {
        std::cout << "PASS: " << name << '\n';
    } else {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}

template<std::size_t N>
std::array<std::uint8_t, N> Hex(const char* text) {
    std::array<std::uint8_t, N> result{};

    auto digit = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };

    for (std::size_t i = 0; i < N; ++i) {
        const int high = digit(text[i * 2]);
        const int low = digit(text[i * 2 + 1]);

        if (high < 0 || low < 0)
            return {};

        result[i] = static_cast<std::uint8_t>(
            (high << 4) | low
        );
    }

    return result;
}

bool CreateFixture(
    const std::array<std::uint8_t, 64>& ciphertext
) {
    std::ofstream file(
        TestPath,
        std::ios::binary | std::ios::trunc
    );

    if (!file.is_open())
        return false;

    file.write(
        reinterpret_cast<const char*>(ciphertext.data()),
        static_cast<std::streamsize>(ciphertext.size())
    );

    return file.good();
}

}

int main() {
    // NIST SP 800-38A, F.5.1 AES-128 CTR.
    const auto key = Hex<16>(
        "2b7e151628aed2a6abf7158809cf4f3c"
    );

    const auto counter = Hex<16>(
        "f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff"
    );

    const auto plaintext = Hex<64>(
        "6bc1bee22e409f96e93d7e117393172a"
        "ae2d8a571e03ac9c9eb76fac45af8e51"
        "30c81c46a35ce411e5fbc1191a0a52ef"
        "f69f2445df4f9b17ad2b417be66c3710"
    );

    const auto ciphertext = Hex<64>(
        "874d6191b620e3261bef6864990db6ce"
        "9806f66b7970fdff8617187bb9fffdff"
        "5ae4df3edbd5d35e5b4f09020db03eab"
        "1e031dda2fbe03d1792170a0f3009cee"
    );

    Check(CreateFixture(ciphertext), "NIST ciphertext fixture created");

    FileReader file;
    Check(file.Open(TestPath), "ciphertext file opened");

    NcaSection section_info;
    section_info.offset = 0;
    section_info.size = 64;
    section_info.present = true;

    NcaSectionReader section;

    Check(
        section.Open(file, 0, 64, section_info),
        "NCA section reader opened"
    );

    AesCtrReader reader;

    Check(
        reader.Open(section, 0, 64, key, counter),
        "AES-CTR reader opened"
    );

    Check(reader.IsOpen(), "AES-CTR reader reports open");
    Check(reader.Size() == 64, "AES-CTR size correct");

    std::array<std::uint8_t, 64> result{};

    Check(
        reader.Read(0, result.data(), result.size()),
        "complete NIST vector decrypted"
    );

    Check(result == plaintext, "NIST plaintext matches exactly");

    std::array<std::uint8_t, 23> partial{};

    Check(
        reader.Read(7, partial.data(), partial.size()),
        "unaligned partial read succeeds"
    );

    bool partial_matches = true;

    for (std::size_t i = 0; i < partial.size(); ++i) {
        if (partial[i] != plaintext[7 + i])
            partial_matches = false;
    }

    Check(partial_matches, "unaligned partial read matches");

    std::array<std::uint8_t, 16> aligned{};

    Check(
        reader.Read(16, aligned.data(), aligned.size()),
        "aligned random access succeeds"
    );

    bool aligned_matches = true;

    for (std::size_t i = 0; i < aligned.size(); ++i) {
        if (aligned[i] != plaintext[16 + i])
            aligned_matches = false;
    }

    Check(aligned_matches, "aligned random access matches");

    Check(
        reader.Read(64, nullptr, 0),
        "zero length read at EOF succeeds"
    );

    Check(
        !reader.Read(65, nullptr, 0),
        "offset beyond EOF rejected"
    );

    Check(
        !reader.Read(60, result.data(), 8),
        "range beyond EOF rejected"
    );

    Check(
        !reader.Read(0, nullptr, 1),
        "null destination rejected"
    );

    AesCtrReader invalid;

    Check(
        !invalid.Open(section, 60, 8, key, counter),
        "section range beyond bounds rejected"
    );

    reader.Close();

    Check(!reader.IsOpen(), "reader closes");
    Check(!reader.Read(0, result.data(), 1), "closed reader rejects read");

    section.Close();
    file.Close();

    std::remove(TestPath);

    std::cout << (failures == 0
        ? "AES CTR READER: TODAS LAS PRUEBAS SUPERADAS\n"
        : "AES CTR READER: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
