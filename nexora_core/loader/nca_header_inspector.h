#pragma once

#include "file_reader.h"
#include "nca_encrypted_key_area.h"
#include "nca_fs_header_inspector.h"
#include "nca_header_crypto.h"
#include "nca_parser.h"

#include <cstdint>
#include <string>

namespace Nexora::Loader {

struct NcaHeaderInspection {
    bool success = false;
    NcaHeaderVersion version = NcaHeaderVersion::Unknown;
    NcaResult nca;
    NcaEncryptedKeyAreaResult encrypted_key_area;
    NcaFsHeaderInspectionResult fs_headers;
    std::string error;
};

NcaHeaderInspection InspectNcaHeader(
    FileReader& reader,
    std::uint64_t offset,
    std::uint64_t size,
    const NcaHeaderKey& key
);

}
