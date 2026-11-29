#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Nexora::Loader {

class FileReader;
class NcaSectionReader;

struct Pfs0Entry {
    std::string name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

struct Pfs0Result {
    bool valid = false;
    std::string error;
    std::uint64_t data_offset = 0;
    std::vector<Pfs0Entry> entries;
};

Pfs0Result ParsePfs0(
    const std::vector<std::uint8_t>& data
);

Pfs0Result ParsePfs0(
    FileReader& reader,
    std::uint64_t file_offset = 0,
    std::uint64_t region_size = 0
);

Pfs0Result ParsePfs0(
    NcaSectionReader& reader,
    std::uint64_t region_size = 0
);

}
