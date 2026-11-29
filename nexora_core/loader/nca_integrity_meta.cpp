#include "nca_integrity_meta.h"

#include <limits>

namespace Nexora::Loader {
namespace {

constexpr std::uint32_t IntegrityMetaMagic = 0x43465649;
constexpr std::size_t LevelsOffset = 0x10;
constexpr std::size_t LevelSize = 0x18;
constexpr std::size_t SignatureSaltOffset = 0xA0;
constexpr std::size_t MasterHashOffset = 0xC0;
constexpr std::size_t ReservedOffset = 0xE0;

std::uint32_t ReadU32Le(const std::uint8_t* data) {
    return static_cast<std::uint32_t>(data[0]) |
        (static_cast<std::uint32_t>(data[1]) << 8) |
        (static_cast<std::uint32_t>(data[2]) << 16) |
        (static_cast<std::uint32_t>(data[3]) << 24);
}

std::uint64_t ReadU64Le(const std::uint8_t* data) {
    std::uint64_t value = 0;

    for (unsigned int i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(data[i]) << (i * 8);
    }

    return value;
}

} // namespace

NcaIntegrityMetaInfoResult ParseNcaIntegrityMetaInfo(
    const std::uint8_t* data,
    std::size_t available_size
) {
    NcaIntegrityMetaInfoResult result;

    if (data == nullptr) {
        result.error = "IntegrityMetaInfo data is null";
        return result;
    }

    if (available_size < NcaIntegrityMetaInfoSize) {
        result.error = "IntegrityMetaInfo is smaller than 0xF8 bytes";
        return result;
    }

    if (ReadU32Le(data) != IntegrityMetaMagic) {
        result.error = "Invalid IntegrityMetaInfo magic";
        return result;
    }

    result.version = ReadU32Le(data + 0x04);
    result.master_hash_size = ReadU32Le(data + 0x08);
    result.max_layers = ReadU32Le(data + 0x0C);

    if (result.master_hash_size == 0 ||
        result.master_hash_size > NcaIntegrityMetaHashSize) {
        result.error = "Invalid IntegrityMetaInfo master hash size";
        return result;
    }

    if (result.max_layers == 0 ||
        result.max_layers > NcaIntegrityMetaMaxLayers) {
        result.error = "Invalid IntegrityMetaInfo layer count";
        return result;
    }

    for (std::size_t i = 0; i < NcaIntegrityMetaMaxLayers; ++i) {
        const std::size_t offset = LevelsOffset + i * LevelSize;
        auto& level = result.levels[i];

        level.logical_offset = ReadU64Le(data + offset);
        level.hash_data_size = ReadU64Le(data + offset + 0x08);
        level.block_size_log2 = ReadU32Le(data + offset + 0x10);
        level.reserved = ReadU32Le(data + offset + 0x14);

        if (i >= result.max_layers) {
            continue;
        }

        if (level.hash_data_size == 0) {
            result.error = "IntegrityMetaInfo contains an empty active level";
            return result;
        }

        if (level.block_size_log2 > 63) {
            result.error = "IntegrityMetaInfo block size exponent is invalid";
            return result;
        }

        if (level.logical_offset >
            std::numeric_limits<std::uint64_t>::max() -
                level.hash_data_size) {
            result.error = "IntegrityMetaInfo level range overflows";
            return result;
        }
    }

    for (std::size_t i = 0; i < result.signature_salt.size(); ++i) {
        result.signature_salt[i] = data[SignatureSaltOffset + i];
    }

    for (std::size_t i = 0; i < result.master_hash.size(); ++i) {
        result.master_hash[i] = data[MasterHashOffset + i];
    }

    for (std::size_t i = 0; i < result.reserved.size(); ++i) {
        result.reserved[i] = data[ReservedOffset + i];
    }

    result.valid = true;
    return result;
}

}
