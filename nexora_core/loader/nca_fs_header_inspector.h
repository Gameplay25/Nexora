#pragma once

#include "nca_fs_header.h"
#include "nca_integrity_meta.h"
#include "nca_header_crypto.h"
#include "nca_parser.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace Nexora::Loader {

struct NcaFsHeaderEntryInspection {
    std::size_t section_index = 0;
    bool hash_valid = false;

    // Copia exacta de los 0x200 bytes del FS Header descifrado.
    std::array<std::uint8_t, NcaFsHeaderSize> raw_header{};

    NcaFsHeaderResult header;
    NcaIntegrityMetaInfoResult integrity_meta;
};

struct NcaFsHeaderInspectionResult {
    bool success = false;
    std::string error;
    std::vector<NcaFsHeaderEntryInspection> entries;

    std::size_t inspected_count = 0;
    std::size_t hash_valid_count = 0;
    std::size_t hash_invalid_count = 0;
    std::size_t header_valid_count = 0;
    std::size_t header_invalid_count = 0;
    std::size_t supported_count = 0;
    std::size_t unsupported_count = 0;
};

// Recibe la cabecera NCA completa, ya descifrada mediante AES-XTS.
// Verifica SHA-256 y analiza únicamente los FS Headers de secciones presentes.
// success indica que el recorrido terminó, no que todos los headers sean válidos.
NcaFsHeaderInspectionResult InspectNcaFsHeaders(
    const NcaHeaderBuffer& decrypted_header,
    const NcaInfo& nca_info
);

}
