#pragma once

#include "key_manager.h"
#include "nca_header_inspector.h"
#include "nsp_parser.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Nexora::Loader {

struct NspNcaInspection {
    std::string file_name;

    std::uint64_t offset = 0;
    std::uint64_t size = 0;

    NcaHeaderInspection inspection;
};

struct NspNcaInspectionResult {
    bool success = false;
    std::string error;

    std::vector<NspNcaInspection> files;

    std::size_t inspected_count = 0;
    std::size_t valid_count = 0;
    std::size_t invalid_count = 0;
};

NspNcaInspectionResult InspectNspNcaFiles(
    FileReader& reader,
    const NspResult& nsp,
    const KeyManager& key_manager
);

}
