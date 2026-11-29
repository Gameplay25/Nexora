#include "partition_fs_inspector.h"

namespace Nexora::Loader {

PartitionFsInspectionResult InspectPartitionFs(
    NcaSectionReader& reader,
    const NcaFsHeaderResult& fs_header,
    std::uint64_t region_size
) {
    PartitionFsInspectionResult result;

    if (!reader.IsOpen()) {
        result.error = "NCA section reader is not open";
        return result;
    }

    if (!fs_header.valid) {
        result.error = fs_header.error.empty()
            ? "NCA filesystem header is invalid"
            : fs_header.error;
        return result;
    }

    if (!fs_header.info.supported) {
        result.error = "NCA filesystem header contains unsupported values";
        return result;
    }

    if (fs_header.info.fs_type != NcaFsType::PartitionFs) {
        result.error = "Filesystem type is not PartitionFS";
        return result;
    }

    if (fs_header.info.encryption_type != NcaFsEncryptionType::None) {
        result.error = "PartitionFS encryption is not supported";
        return result;
    }

    result.pfs0 = ParsePfs0(reader, region_size);

    if (!result.pfs0.valid) {
        result.error = result.pfs0.error.empty()
            ? "PartitionFS PFS0 structure is invalid"
            : result.pfs0.error;
        return result;
    }

    result.success = true;
    return result;
}

}
