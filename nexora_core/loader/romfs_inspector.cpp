#include "romfs_inspector.h"

#include <array>
#include <limits>

namespace Nexora::Loader {

RomFsInspectionResult InspectRomFs(
    NcaSectionReader& reader,
    const NcaFsHeaderResult& fs_header,
    const NcaIntegrityMetaInfoResult& integrity_meta
) {
    RomFsInspectionResult result;

    if (!reader.IsOpen()) {
        result.error = "RomFS section reader is not open";
        return result;
    }

    if (!fs_header.valid) {
        result.error = "RomFS FS Header is invalid";
        return result;
    }

    if (!fs_header.info.supported) {
        result.error = "RomFS FS Header contains unsupported values";
        return result;
    }

    if (fs_header.info.fs_type != NcaFsType::RomFs) {
        result.error = "NCA section is not RomFS";
        return result;
    }

    if (fs_header.info.encryption_type != NcaFsEncryptionType::None) {
        result.error = "RomFS section encryption is not supported";
        return result;
    }

    if (fs_header.info.hash_type !=
            NcaFsHashType::HierarchicalIntegrity &&
        fs_header.info.hash_type !=
            NcaFsHashType::HierarchicalIntegritySha3) {
        result.error = "RomFS section does not use hierarchical integrity";
        return result;
    }

    if (!integrity_meta.valid) {
        result.error = "RomFS IntegrityMetaInfo is invalid";
        return result;
    }

    result.integrity_meta = integrity_meta;

    if (integrity_meta.max_layers == 0 ||
        integrity_meta.max_layers > NcaIntegrityMetaMaxLayers) {
        result.error = "RomFS IVFC layer count is invalid";
        return result;
    }

    const std::uint32_t last_index = integrity_meta.max_layers - 1;
    const auto& last_level = integrity_meta.levels[last_index];

    const std::uint64_t section_size = reader.Size();

    if (last_level.logical_offset > section_size ||
        last_level.hash_data_size >
            section_size - last_level.logical_offset) {
        result.error = "RomFS final IVFC level exceeds section bounds";
        return result;
    }

    if (last_level.hash_data_size < RomFsHeaderSize) {
        result.error = "RomFS final IVFC level is too small for its header";
        return result;
    }

    if (last_level.logical_offset >
        std::numeric_limits<std::uint64_t>::max() - RomFsHeaderSize) {
        result.error = "RomFS header offset overflows";
        return result;
    }

    const std::uint64_t header_end =
        last_level.logical_offset + RomFsHeaderSize;

    const std::uint64_t level_end =
        last_level.logical_offset + last_level.hash_data_size;

    if (header_end > level_end) {
        result.error = "RomFS header exceeds final IVFC level";
        return result;
    }

    std::array<std::uint8_t, RomFsHeaderSize> header_data{};

    if (!reader.Read(
            last_level.logical_offset,
            header_data.data(),
            header_data.size())) {
        result.error = "Failed to read RomFS header from final IVFC level";
        return result;
    }

    result.header = ParseRomFsHeader(
        header_data.data(),
        header_data.size(),
        last_level.hash_data_size
    );

    if (!result.header.valid) {
        result.error = result.header.error;
        return result;
    }

    result.header_section_offset = last_level.logical_offset;
    result.data_level_index = last_index;
    result.success = true;

    return result;
}

}
