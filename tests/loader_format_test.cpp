#include "loader/format_detector.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using Nexora::Loader::DetectFormat;
using Nexora::Loader::FileFormat;
using Nexora::Loader::InspectFile;

static void Put(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    const std::string& value
) {
    for (std::size_t i = 0; i < value.size(); ++i) {
        data[offset + i] = static_cast<std::uint8_t>(value[i]);
    }
}

int main() {
    std::vector<std::uint8_t> xci(0x104);
    Put(xci, 0x100, "HEAD");
    if (DetectFormat(xci) != FileFormat::Xci) return 1;

    std::vector<std::uint8_t> pfs0(16);
    Put(pfs0, 0, "PFS0");
    if (DetectFormat(pfs0) != FileFormat::Pfs0) return 2;

    std::vector<std::uint8_t> nca(0x204);
    Put(nca, 0x200, "NCA3");
    if (DetectFormat(nca) != FileFormat::Nca) return 3;

    std::vector<std::uint8_t> zip(4);
    Put(zip, 0, "PK\x03\x04");
    if (DetectFormat(zip) != FileFormat::Zip) return 4;

    std::vector<std::uint8_t> nro(0x14);
    Put(nro, 0x10, "NRO0");
    if (DetectFormat(nro) != FileFormat::Nro) return 5;

    std::vector<std::uint8_t> nso(4);
    Put(nso, 0, "NSO0");
    if (DetectFormat(nso) != FileFormat::Nso) return 6;

    std::vector<std::uint8_t> unknown(64, 0);
    if (DetectFormat(unknown) != FileFormat::Unknown) return 7;

    const std::string path = "nexora_loader_test.bin";

    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return 8;
        file.write(
            reinterpret_cast<const char*>(pfs0.data()),
            static_cast<std::streamsize>(pfs0.size())
        );
    }

    const auto inspected = InspectFile(path);
    std::remove(path.c_str());

    if (!inspected.opened) return 9;
    if (inspected.file_size != 16) return 10;
    if (inspected.format != FileFormat::Pfs0) return 11;

    const auto missing = InspectFile("nexora_missing_file.bin");
    if (missing.opened) return 12;

    std::cout << "XCI, PFS0, NCA, ZIP, NRO y NSO: OK\n";
    std::cout << "Archivos desconocidos: rechazo correcto\n";
    std::cout << "Inspeccion de archivos reales: OK\n";
    std::cout << "NEXORA LOADER: todas las pruebas superadas\n";

    return 0;
}
