#include "loader/nca_fs_header.h"

#include <array>
#include <cstdint>
#include <iostream>

using namespace Nexora::Loader;

int main() {
    std::array<std::uint8_t, NcaFsHeaderSize> raw{};

    // FS Header v2: RomFS, Integrity, AES-CTR, Integrity metadata.
    raw[0] = 2;
    raw[1] = 0;
    raw[2] = 0;
    raw[3] = 3;
    raw[4] = 3;
    raw[5] = 1;

    const std::array<std::uint8_t, 8> expected{
        0x01, 0x23, 0x45, 0x67,
        0x89, 0xAB, 0xCD, 0xEF
    };

    for (std::size_t i = 0; i < expected.size(); ++i)
        raw[0x140 + i] = expected[i];

    const auto result = ParseNcaFsHeader(raw.data(), raw.size());

    int failures = 0;

    auto check = [&](bool condition, const char* name) {
        std::cout << (condition ? "PASS: " : "FAIL: ")
                  << name << '\n';
        if (!condition)
            ++failures;
    };

    check(result.valid, "FS Header parses");
    check(result.info.supported, "FS Header types supported");
    check(
        result.info.section_ctr == expected,
        "raw section CTR bytes preserved"
    );

    check(
        result.info.generation == 0x67452301,
        "generation remains little-endian"
    );

    check(
        result.info.secure_value == 0xEFCDAB89,
        "secure value remains little-endian"
    );

    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
