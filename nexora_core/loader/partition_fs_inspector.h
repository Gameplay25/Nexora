#pragma once

#include "nca_fs_header.h"
#include "nca_section_reader.h"
#include "pfs0_parser.h"

#include <cstdint>
#include <string>

namespace Nexora::Loader {

struct PartitionFsInspectionResult {
    bool success = false;
    std::string error;
    Pfs0Result pfs0;
};

// Analiza un PartitionFS únicamente cuando su FS Header es válido,
// compatible y declara que la sección no está cifrada.
//
// No verifica las capas de integridad ni la autenticidad del contenido.
PartitionFsInspectionResult InspectPartitionFs(
    NcaSectionReader& reader,
    const NcaFsHeaderResult& fs_header,
    std::uint64_t region_size = 0
);

}
