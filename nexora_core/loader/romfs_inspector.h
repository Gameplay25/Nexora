#pragma once

#include "nca_fs_header.h"
#include "nca_integrity_meta.h"
#include "nca_section_reader.h"
#include "romfs_header.h"

#include <cstdint>
#include <string>

namespace Nexora::Loader {

struct RomFsInspectionResult {
    bool success = false;
    std::string error;

    NcaIntegrityMetaInfoResult integrity_meta;
    RomFsHeaderResult header;

    std::uint64_t header_section_offset = 0;
    std::uint32_t data_level_index = 0;
};

// integrity_meta procede del FS Header descifrado,
// no de una lectura adicional de la sección RomFS.
RomFsInspectionResult InspectRomFs(
    NcaSectionReader& reader,
    const NcaFsHeaderResult& fs_header,
    const NcaIntegrityMetaInfoResult& integrity_meta
);

}
