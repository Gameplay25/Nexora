#include "loader/nca_fs_header.h"

#include <array>
#include <cstdint>
#include <iostream>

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

std::array<std::uint8_t, NcaFsHeaderSize> MakeHeader(
    std::uint8_t fs_type = 1,
    std::uint8_t hash_type = 2,
    std::uint8_t encryption_type = 3,
    std::uint8_t metadata_hash_type = 0
) {
    std::array<std::uint8_t, NcaFsHeaderSize> data{};

    data[0] = 2;
    data[2] = fs_type;
    data[3] = hash_type;
    data[4] = encryption_type;
    data[5] = metadata_hash_type;

    return data;
}

}

int main() {
    {
        const auto data = MakeHeader();
        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid && result.info.supported,
              "valid PartitionFS header");

        Check(result.info.fs_type == NcaFsType::PartitionFs,
              "PartitionFS decoded");

        Check(result.info.hash_type ==
                  NcaFsHashType::HierarchicalSha256,
              "SHA256 hash type decoded");

        Check(result.info.encryption_type ==
                  NcaFsEncryptionType::AesCtr,
              "AES-CTR encryption decoded");
    }

    {
        const auto data = MakeHeader(0, 3, 1, 1);
        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid && result.info.supported,
              "valid RomFS header");

        Check(result.info.fs_type == NcaFsType::RomFs,
              "RomFS decoded");

        Check(result.info.metadata_hash_type ==
                  NcaFsMetadataHashType::HierarchicalIntegrity,
              "metadata hash type decoded");
    }

    {
        const auto data = MakeHeader();
        const auto result = ParseNcaFsHeader(data.data(), 0x1FF);

        Check(!result.valid, "truncated header rejected");
    }

    {
        const auto result =
            ParseNcaFsHeader(nullptr, NcaFsHeaderSize);

        Check(!result.valid, "null input rejected");
    }

    {
        auto data = MakeHeader();
        data[0] = 3;

        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(!result.valid, "unsupported version rejected");
    }

    {
        const auto data = MakeHeader(9, 2, 3, 0);
        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid && !result.info.supported,
              "unknown filesystem type remains structurally valid");

        Check(result.info.raw_fs_type == 9 &&
                  result.info.fs_type == NcaFsType::Unknown,
              "unknown filesystem value preserved");
    }

    {
        const auto data = MakeHeader(1, 9, 3, 0);
        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid && !result.info.supported,
              "unknown hash type handled safely");

        Check(result.info.raw_hash_type == 9,
              "unknown hash value preserved");
    }

    {
        const auto data = MakeHeader(1, 2, 9, 0);
        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid && !result.info.supported,
              "unknown encryption type handled safely");
    }

    {
        const auto data = MakeHeader(1, 2, 3, 9);
        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid && !result.info.supported,
              "unknown metadata hash type handled safely");
    }


    {
        auto data = MakeHeader();

        // generation = 0x12345678
        data[0x140] = 0x78;
        data[0x141] = 0x56;
        data[0x142] = 0x34;
        data[0x143] = 0x12;

        // secure_value = 0xA1B2C3D4
        data[0x144] = 0xD4;
        data[0x145] = 0xC3;
        data[0x146] = 0xB2;
        data[0x147] = 0xA1;

        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(result.valid, "generation and secure value header accepted");
        Check(
            result.info.generation == 0x12345678,
            "generation decoded as little-endian u32"
        );
        Check(
            result.info.secure_value == 0xA1B2C3D4,
            "secure value decoded as little-endian u32"
        );
    }

    {
        auto data = MakeHeader();

        const auto result = ParseNcaFsHeader(data.data(), data.size());

        Check(
            result.valid &&
            result.info.generation == 0 &&
            result.info.secure_value == 0,
            "zero generation and secure value accepted"
        );
    }

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All NCA FS header tests passed\n";
    return 0;
}
