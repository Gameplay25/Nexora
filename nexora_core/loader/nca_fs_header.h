#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::size_t NcaFsHeaderSize = 0x200;

enum class NcaFsType : std::uint8_t {
    RomFs = 0,
    PartitionFs = 1,
    Unknown = 0xFF
};

enum class NcaFsHashType : std::uint8_t {
    Auto = 0,
    None = 1,
    HierarchicalSha256 = 2,
    HierarchicalIntegrity = 3,
    AutoSha3 = 4,
    HierarchicalSha3_256 = 5,
    HierarchicalIntegritySha3 = 6,
    Unknown = 0xFF
};

enum class NcaFsEncryptionType : std::uint8_t {
    Auto = 0,
    None = 1,
    AesXts = 2,
    AesCtr = 3,
    AesCtrEx = 4,
    AesCtrSkipLayerHash = 5,
    AesCtrExSkipLayerHash = 6,
    Unknown = 0xFF
};

enum class NcaFsMetadataHashType : std::uint8_t {
    None = 0,
    HierarchicalIntegrity = 1,
    Unknown = 0xFF
};

struct NcaFsHeaderInfo {
    std::uint16_t version = 0;

    // Metadatos adicionales del FS Header.
    // No deben interpretarse como un contador AES-CTR.
    std::uint32_t generation = 0;
    std::uint32_t secure_value = 0;

    // Bytes originales del rango FS Header [0x140, 0x148).
    // Se conservan sin reinterpretar para la construcción AES-CTR.
    std::array<std::uint8_t, 8> section_ctr{};

    std::uint8_t raw_fs_type = 0;
    std::uint8_t raw_hash_type = 0;
    std::uint8_t raw_encryption_type = 0;
    std::uint8_t raw_metadata_hash_type = 0;

    NcaFsType fs_type = NcaFsType::Unknown;
    NcaFsHashType hash_type = NcaFsHashType::Unknown;
    NcaFsEncryptionType encryption_type =
        NcaFsEncryptionType::Unknown;
    NcaFsMetadataHashType metadata_hash_type =
        NcaFsMetadataHashType::Unknown;

    bool supported = false;
};

struct NcaFsHeaderResult {
    bool valid = false;
    std::string error;
    NcaFsHeaderInfo info;
};

// Recibe exclusivamente los 0x200 bytes del FS header
// en texto plano. No realiza descifrado.
NcaFsHeaderResult ParseNcaFsHeader(
    const std::uint8_t* data,
    std::size_t available_size
);

}
