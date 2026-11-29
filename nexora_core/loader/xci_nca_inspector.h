#pragma once

#include "key_manager.h"
#include "nca_header_inspector.h"
#include "xci_parser.h"
#include <cstddef>
#include <cstdint>

#include <string>
#include <vector>

namespace Nexora::Loader {

struct XciNcaInspection {
    std::string partition_name;
    std::string file_name;

    std::uint64_t offset = 0;
    std::uint64_t size = 0;

    NcaHeaderInspection inspection;
};

struct XciNcaInspectionResult {
    bool success = false;
    std::string error;

    std::vector<XciNcaInspection> files;

    std::size_t inspected_count = 0;
    std::size_t valid_count = 0;
    std::size_t invalid_count = 0;
};

XciNcaInspectionResult InspectXciNcaFiles(
    FileReader& reader,
    const XciResult& xci,
    const KeyManager& key_manager
);

}
