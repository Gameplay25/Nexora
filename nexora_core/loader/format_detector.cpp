#include "format_detector.h"

#include <algorithm>
#include <array>
#include <fstream>

namespace Nexora::Loader {

namespace {

bool Matches(
    const std::vector<std::uint8_t>& data,
    std::size_t offset,
    const char* magic,
    std::size_t length
) {
    if (offset > data.size() || length > data.size() - offset) {
        return false;
    }

    for (std::size_t i = 0; i < length; ++i) {
        if (data[offset + i] !=
            static_cast<std::uint8_t>(magic[i])) {
            return false;
        }
    }

    return true;
}

}

FileFormat DetectFormat(const std::vector<std::uint8_t>& data) {
    if (Matches(data, 0x100, "HEAD", 4)) {
        return FileFormat::Xci;
    }

    if (Matches(data, 0, "PFS0", 4) && data.size() >= 16) {
        return FileFormat::Pfs0;
    }

    if (Matches(data, 0x200, "NCA0", 4) ||
        Matches(data, 0x200, "NCA2", 4) ||
        Matches(data, 0x200, "NCA3", 4)) {
        return FileFormat::Nca;
    }

    if (Matches(data, 0, "PK\x03\x04", 4) ||
        Matches(data, 0, "PK\x05\x06", 4) ||
        Matches(data, 0, "PK\x07\x08", 4)) {
        return FileFormat::Zip;
    }

    if (Matches(data, 0x10, "NRO0", 4)) {
        return FileFormat::Nro;
    }

    if (Matches(data, 0, "NSO0", 4)) {
        return FileFormat::Nso;
    }

    return FileFormat::Unknown;
}

InspectionResult InspectFile(const std::string& path) {
    InspectionResult result;

    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        return result;
    }

    const std::streampos end = file.tellg();

    if (end < 0) {
        return result;
    }

    result.opened = true;
    result.file_size = static_cast<std::uint64_t>(end);

    constexpr std::size_t HeaderSize = 0x204;
    const std::size_t read_size = static_cast<std::size_t>(
        std::min<std::uint64_t>(result.file_size, HeaderSize)
    );

    std::vector<std::uint8_t> header(read_size);

    file.seekg(0, std::ios::beg);

    if (read_size > 0) {
        file.read(
            reinterpret_cast<char*>(header.data()),
            static_cast<std::streamsize>(read_size)
        );

        if (!file) {
            result.opened = false;
            return result;
        }
    }

    result.format = DetectFormat(header);
    return result;
}

const char* FormatName(FileFormat format) {
    switch (format) {
        case FileFormat::Xci: return "XCI";
        case FileFormat::Pfs0: return "PFS0 / NSP";
        case FileFormat::Nca: return "NCA";
        case FileFormat::Zip: return "ZIP";
        case FileFormat::Nro: return "NRO";
        case FileFormat::Nso: return "NSO";
        default: return "Desconocido";
    }
}

}
