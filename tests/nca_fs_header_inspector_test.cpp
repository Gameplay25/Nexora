#include "loader/nca_fs_header_inspector.h"

#include <array>
#include <cstdint>
#include <iostream>

#include <openssl/evp.h>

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

void MakeFsHeader(
    NcaHeaderBuffer& buffer,
    std::size_t index,
    std::uint8_t fs_type = 1,
    std::uint8_t hash_type = 2,
    std::uint8_t encryption_type = 3,
    std::uint8_t metadata_hash_type = 0
) {
    const std::size_t offset = 0x400 + index * NcaFsHeaderSize;

    buffer[offset] = 2;
    buffer[offset + 2] = fs_type;
    buffer[offset + 3] = hash_type;
    buffer[offset + 4] = encryption_type;
    buffer[offset + 5] = metadata_hash_type;
}

bool WriteExpectedHash(NcaHeaderBuffer& buffer, std::size_t index) {
    const std::size_t header_offset =
        0x400 + index * NcaFsHeaderSize;

    const std::size_t hash_offset =
        0x280 + index * 0x20;

    unsigned int digest_size = 0;

    return EVP_Digest(
        buffer.data() + header_offset,
        NcaFsHeaderSize,
        buffer.data() + hash_offset,
        &digest_size,
        EVP_sha256(),
        nullptr) == 1 && digest_size == 0x20;
}

NcaInfo MakeNcaInfo(std::initializer_list<std::size_t> present_sections) {
    NcaInfo info{};

    for (const std::size_t index : present_sections) {
        info.sections[index].present = true;
    }

    return info;
}

}

int main() {
    {
        NcaHeaderBuffer buffer{};
        MakeFsHeader(buffer, 0);
        const bool hash_written = WriteExpectedHash(buffer, 0);

        const auto info = MakeNcaInfo({0});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(hash_written, "SHA-256 fixture generated");
        Check(result.success && result.entries.size() == 1,
              "single present section inspected");

        Check(result.entries[0].hash_valid,
              "valid FS Header hash accepted");

        Check(result.entries[0].header.valid &&
                  result.entries[0].header.info.fs_type ==
                      NcaFsType::PartitionFs,
              "PartitionFS header parsed");

        Check(result.entries[0].raw_header[0] == 2 &&
                  result.entries[0].raw_header[2] == 1,
              "original FS Header bytes preserved");

        Check(result.inspected_count == 1 &&
                  result.hash_valid_count == 1 &&
                  result.header_valid_count == 1 &&
                  result.supported_count == 1,
              "valid header statistics");
    }

    {
        NcaHeaderBuffer buffer{};
        MakeFsHeader(buffer, 1, 0, 3, 1, 1);
        WriteExpectedHash(buffer, 1);

        const auto info = MakeNcaInfo({1});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(result.success && result.entries.size() == 1,
              "second section inspected");

        Check(result.entries[0].section_index == 1 &&
                  result.entries[0].hash_valid,
              "section index one uses matching hash slot");

        Check(result.entries[0].header.valid &&
                  result.entries[0].header.info.fs_type ==
                      NcaFsType::RomFs,
              "RomFS header parsed");
    }

    {
        NcaHeaderBuffer buffer{};
        MakeFsHeader(buffer, 0);
        WriteExpectedHash(buffer, 0);

        // Corrompe la entrada SHA-256 sin alterar el FS Header.
        buffer[0x280] ^= 0xFF;

        const auto info = MakeNcaInfo({0});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(result.success, "hash mismatch does not abort inspection");
        Check(!result.entries[0].hash_valid,
              "incorrect SHA-256 detected");
        Check(result.entries[0].header.valid,
              "header remains available for diagnostics");

        Check(result.hash_invalid_count == 1 &&
                  result.header_valid_count == 1 &&
                  result.supported_count == 1,
              "hash mismatch statistics remain independent");
    }

    {
        NcaHeaderBuffer buffer{};
        MakeFsHeader(buffer, 0);
        buffer[0x400] = 3;
        WriteExpectedHash(buffer, 0);

        const auto info = MakeNcaInfo({0});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(result.success && result.entries.size() == 1,
              "invalid FS Header does not abort traversal");
        Check(result.entries[0].hash_valid,
              "hash can match an invalid header");
        Check(!result.entries[0].header.valid,
              "invalid FS Header version rejected");

        Check(result.hash_valid_count == 1 &&
                  result.header_invalid_count == 1 &&
                  result.supported_count == 0 &&
                  result.unsupported_count == 0,
              "structurally invalid header statistics");
    }

    {
        NcaHeaderBuffer buffer{};

        MakeFsHeader(buffer, 0);
        MakeFsHeader(buffer, 2, 0, 3, 1, 1);

        WriteExpectedHash(buffer, 0);
        WriteExpectedHash(buffer, 2);

        const auto info = MakeNcaInfo({0, 2});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(result.success && result.entries.size() == 2,
              "multiple present sections inspected");

        Check(result.entries[0].section_index == 0 &&
                  result.entries[1].section_index == 2,
              "section indexes preserved");

        Check(result.entries[0].hash_valid &&
                  result.entries[1].hash_valid,
              "independent hashes verified");
    }

    {
        NcaHeaderBuffer buffer{};
        MakeFsHeader(buffer, 0);

        // No hay sección presente. No debe analizarse el contenido.
        const auto info = MakeNcaInfo({});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(result.success && result.entries.empty(),
              "no present sections produces empty successful result");

        Check(result.inspected_count == 0 &&
                  result.hash_valid_count == 0 &&
                  result.header_valid_count == 0,
              "empty inspection has zero statistics");
    }

    {
        NcaHeaderBuffer buffer{};
        MakeFsHeader(buffer, 0, 9, 2, 3, 0);
        WriteExpectedHash(buffer, 0);

        const auto info = MakeNcaInfo({0});
        const auto result = InspectNcaFsHeaders(buffer, info);

        Check(result.success && result.entries[0].hash_valid,
              "unknown filesystem value hash verified");

        Check(result.entries[0].header.valid &&
                  !result.entries[0].header.info.supported,
              "unknown filesystem type preserved as unsupported");

        Check(result.header_valid_count == 1 &&
                  result.unsupported_count == 1 &&
                  result.supported_count == 0,
              "unsupported header statistics");
    }

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All NCA FS header inspector tests passed\n";
    return 0;
}
