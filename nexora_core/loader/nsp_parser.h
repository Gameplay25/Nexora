#pragma once

#include "pfs0_parser.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Nexora::Loader {

class FileReader;

struct NspNcaFile {
    std::string name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

struct NspResult {
    bool valid = false;
    std::string error;

    std::uint64_t pfs0_offset = 0;
    std::uint64_t package_size = 0;

    Pfs0Result pfs0;
    std::vector<NspNcaFile> nca_files;
};

NspResult ParseNsp(
    FileReader& reader,
    std::uint64_t file_offset = 0,
    std::uint64_t package_size = 0
);

}
