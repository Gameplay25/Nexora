#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Nexora::Loader {

class FileReader;

struct Hfs0Entry {
    std::string name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
    std::uint32_t hashed_size = 0;
    std::vector<std::uint8_t> hash;
};

struct Hfs0Result {
    bool valid = false;
    std::string error;
    std::uint64_t data_offset = 0;
    std::vector<Hfs0Entry> entries;
};

Hfs0Result ParseHfs0(
    FileReader& reader,
    std::uint64_t file_offset = 0,
    std::uint64_t region_size = 0
);

}
