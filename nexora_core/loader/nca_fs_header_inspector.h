#pragma once

#include "nca_fs_header.h"
#include "nca_header_crypto.h"
#include "nca_parser.h"

#include <cstddef>
#include <string>
#include <vector>

namespace Nexora::Loader {

struct NcaFsHeaderEntryInspection {
    std::size_t section_index = 0;
    bool hash_valid = false;
    NcaFsHeaderResult header;
};

struct NcaFsHeaderInspectionResult {
    bool success = false;
    std::string error;
    std::vector<NcaFsHeaderEntryInspection> entries;
};

// Recibe la cabecera NCA completa, ya descifrada mediante AES-XTS.
// Verifica SHA-256 y analiza únicamente los FS Headers de secciones presentes.
// success indica que el recorrido terminó, no que todos los headers sean válidos.
NcaFsHeaderInspectionResult InspectNcaFsHeaders(
    const NcaHeaderBuffer& decrypted_header,
    const NcaInfo& nca_info
);

}
