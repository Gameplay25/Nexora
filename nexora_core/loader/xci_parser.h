#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "hfs0_parser.h"

namespace Nexora::Loader {

class FileReader;

struct XciNcaFile {
    std::string name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

struct XciPartition {
    std::string name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
    Hfs0Result hfs0;
    std::vector<XciNcaFile> nca_files;
};

struct XciResult {
    bool valid = false;
    std::string error;

    std::uint64_t hfs0_offset = 0;
    std::uint64_t hfs0_header_size = 0;
    std::uint64_t hfs0_region_size = 0;

    Hfs0Result hfs0;
    std::vector<XciPartition> partitions;
};

XciResult ParseXci(FileReader& reader);

}
