#include "nca_fs_header.h"

#include <algorithm>

namespace Nexora::Loader {
namespace {

std::uint16_t ReadU16Le(const std::uint8_t* data) {
    return static_cast<std::uint16_t>(data[0]) |
        (static_cast<std::uint16_t>(data[1]) << 8);
}

std::uint32_t ReadU32Le(const std::uint8_t* data) {
    return static_cast<std::uint32_t>(data[0]) |
        (static_cast<std::uint32_t>(data[1]) << 8) |
        (static_cast<std::uint32_t>(data[2]) << 16) |
        (static_cast<std::uint32_t>(data[3]) << 24);
}

NcaFsType DecodeFsType(std::uint8_t value) {
    switch (value) {
    case 0: return NcaFsType::RomFs;
    case 1: return NcaFsType::PartitionFs;
    default: return NcaFsType::Unknown;
    }
}

NcaFsHashType DecodeHashType(std::uint8_t value) {
    if (value <= 6) {
        return static_cast<NcaFsHashType>(value);
    }
    return NcaFsHashType::Unknown;
}

NcaFsEncryptionType DecodeEncryptionType(std::uint8_t value) {
    if (value <= 6) {
        return static_cast<NcaFsEncryptionType>(value);
    }
    return NcaFsEncryptionType::Unknown;
}

NcaFsMetadataHashType DecodeMetadataHashType(std::uint8_t value) {
    switch (value) {
    case 0: return NcaFsMetadataHashType::None;
    case 1:
        return NcaFsMetadataHashType::HierarchicalIntegrity;
    default:
        return NcaFsMetadataHashType::Unknown;
    }
}

}

NcaFsHeaderResult ParseNcaFsHeader(
    const std::uint8_t* data,
    std::size_t available_size
) {
    NcaFsHeaderResult result;

    if (data == nullptr) {
        result.error = "FS header data is null";
        return result;
    }

    if (available_size < NcaFsHeaderSize) {
        result.error = "FS header is smaller than 0x200 bytes";
        return result;
    }

    result.info.version = ReadU16Le(data);

    if (result.info.version != 2) {
        result.error = "Unsupported NCA FS header version";
        return result;
    }

    result.info.generation = ReadU32Le(data + 0x140);
    result.info.secure_value = ReadU32Le(data + 0x144);
    std::copy_n(
        data + 0x140,
        result.info.section_ctr.size(),
        result.info.section_ctr.begin()
    );

    result.info.raw_fs_type = data[0x02];
    result.info.raw_hash_type = data[0x03];
    result.info.raw_encryption_type = data[0x04];
    result.info.raw_metadata_hash_type = data[0x05];

    result.info.fs_type =
        DecodeFsType(result.info.raw_fs_type);

    result.info.hash_type =
        DecodeHashType(result.info.raw_hash_type);

    result.info.encryption_type =
        DecodeEncryptionType(result.info.raw_encryption_type);

    result.info.metadata_hash_type =
        DecodeMetadataHashType(result.info.raw_metadata_hash_type);

    result.valid = true;

    result.info.supported =
        result.info.fs_type != NcaFsType::Unknown &&
        result.info.hash_type != NcaFsHashType::Unknown &&
        result.info.encryption_type != NcaFsEncryptionType::Unknown &&
        result.info.metadata_hash_type !=
            NcaFsMetadataHashType::Unknown;

    if (!result.info.supported) {
        result.error = "FS header contains an unknown type value";
    }

    return result;
}

}
