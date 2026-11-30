#include "loader/romfs_ivfc_header.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <limits>

using namespace Nexora::Loader;

namespace {

int failures = 0;

void Check(bool condition, const char* name) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << name << '\n';
    } else {
        std::cout << "PASS: " << name << '\n';
    }
}

void WriteU32(std::uint8_t* data, std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

void WriteU64(std::uint8_t* data, std::uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

std::array<std::uint8_t, RomFsIvfcHeaderSize> MakeValid() {
    std::array<std::uint8_t, RomFsIvfcHeaderSize> data{};

    WriteU32(data.data(), 0x43465649);
    WriteU32(data.data() + 0x04, 0x00010000);
    WriteU32(data.data() + 0x08, 0x20);
    WriteU32(data.data() + 0x0C, 4);

    for (std::size_t i = 0; i < 4; ++i) {
        const std::size_t offset = 0x10 + i * 0x18;

        WriteU64(data.data() + offset, i * 0x2000);
        WriteU64(data.data() + offset + 0x08, 0x2000);
        WriteU32(data.data() + offset + 0x10, 12);
    }

    data[0xA0] = 0xA5;
    data[0xC0] = 0x5A;

    return data;
}

}

int main() {
    {
        auto data = MakeValid();

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(result.valid, "valid IVFC header accepted");
        Check(result.id == 0x00010000, "IVFC identifier preserved");
        Check(result.master_hash_size == 0x20,
              "master hash size decoded");
        Check(result.num_levels == 4, "level count decoded");
        Check(result.levels[1].logical_offset == 0x2000 &&
                  result.levels[1].hash_data_size == 0x2000,
              "level offsets and sizes decoded");
        Check(result.levels[2].block_size_log2 == 12,
              "block size exponent decoded");
        Check(result.salt[0] == 0xA5 &&
                  result.master_hash[0] == 0x5A,
              "salt and master hash preserved");
    }

    {
        const auto result = ParseRomFsIvfcHeader(nullptr, 0);
        Check(!result.valid, "null pointer rejected");
    }

    {
        auto data = MakeValid();

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size() - 1);

        Check(!result.valid, "truncated IVFC header rejected");
    }

    {
        auto data = MakeValid();
        WriteU32(data.data(), 0);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "invalid IVFC magic rejected");
    }

    {
        auto data = MakeValid();
        WriteU32(data.data() + 0x08, 0);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "zero master hash size rejected");
    }

    {
        auto data = MakeValid();
        WriteU32(data.data() + 0x08, 0x21);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "oversized master hash rejected");
    }

    {
        auto data = MakeValid();
        WriteU32(data.data() + 0x0C, 0);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "zero level count rejected");
    }

    {
        auto data = MakeValid();
        WriteU32(data.data() + 0x0C, 7);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "excessive level count rejected");
    }

    {
        auto data = MakeValid();
        WriteU32(data.data() + 0x10 + 0x10, 64);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "invalid block exponent rejected");
    }

    {
        auto data = MakeValid();

        WriteU64(
            data.data() + 0x10,
            std::numeric_limits<std::uint64_t>::max() - 4
        );
        WriteU64(data.data() + 0x18, 16);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "overflowing level range rejected");
    }

    {
        auto data = MakeValid();
        WriteU64(data.data() + 0x18, 0);

        const auto result =
            ParseRomFsIvfcHeader(data.data(), data.size());

        Check(!result.valid, "empty active level rejected");
    }

    {
        auto ivfc = MakeValid();
        std::array<std::uint8_t, 0x200> fs_header{};

        for (std::size_t i = 0; i < ivfc.size(); ++i) {
            fs_header[0x08 + i] = ivfc[i];
        }

        const auto result = ParseRomFsIvfcHeader(
            fs_header.data() + 0x08,
            fs_header.size() - 0x08
        );

        Check(result.valid,
              "IVFC parsed from RomFS FS Header offset 0x08");
        Check(result.id == 0x00010000,
              "FS Header IVFC identifier preserved");
    }

    std::cout << (failures == 0
        ? "ROMFS IVFC HEADER: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS IVFC HEADER: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
