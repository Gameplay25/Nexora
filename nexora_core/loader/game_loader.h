#pragma once

#include "file_reader.h"
#include "format_detector.h"
#include "key_manager.h"
#include "nca_header_inspector.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Nexora::Loader {

struct GameNcaInspection {
    std::string partition_name;
    std::string file_name;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
    NcaHeaderInspection inspection;
};

struct GameLoadResult {
    bool success = false;
    FileFormat format = FileFormat::Unknown;
    std::string error;
    std::uint64_t file_size = 0;

    std::vector<GameNcaInspection> files;

    std::size_t inspected_count = 0;
    std::size_t valid_count = 0;
    std::size_t invalid_count = 0;
};

GameLoadResult LoadGame(
    FileReader& reader,
    const KeyManager& key_manager
);

}
