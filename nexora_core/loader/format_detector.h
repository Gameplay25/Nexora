#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Nexora::Loader {

enum class FileFormat {
    Unknown,
    Xci,
    Pfs0,
    Nca,
    Zip,
    Nro,
    Nso
};

struct InspectionResult {
    FileFormat format = FileFormat::Unknown;
    bool opened = false;
    std::uint64_t file_size = 0;
};

FileFormat DetectFormat(const std::vector<std::uint8_t>& data);
InspectionResult InspectFile(const std::string& path);
const char* FormatName(FileFormat format);

}
