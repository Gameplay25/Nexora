#include "loader/file_reader.h"
#include "loader/nca_parser.h"
#include "loader/nca_section_reader.h"
#include "loader/pfs0_parser.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

void WriteU32(std::vector<std::uint8_t>& data,
              std::size_t offset,
              std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

void WriteU64(std::vector<std::uint8_t>& data,
              std::size_t offset,
              std::uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

bool Fail(const std::string& message) {
    std::cerr << "FALLO: " << message << '\n';
    return false;
}

}

int main() {
    constexpr std::size_t SectionOffset = 0x100;

    // PFS0: cabecera + una entrada + nombre + cuatro bytes.
    std::vector<std::uint8_t> pfs0(0x10 + 0x18 + 9 + 4, 0);

    pfs0[0] = 'P';
    pfs0[1] = 'F';
    pfs0[2] = 'S';
    pfs0[3] = '0';

    WriteU32(pfs0, 4, 1);
    WriteU32(pfs0, 8, 9);

    WriteU64(pfs0, 0x10, 0);
    WriteU64(pfs0, 0x18, 4);
    WriteU32(pfs0, 0x20, 0);

    const std::string name = "test.bin";
    for (std::size_t i = 0; i < name.size(); ++i) {
        pfs0[0x28 + i] = static_cast<std::uint8_t>(name[i]);
    }

    const std::size_t payload_offset = 0x10 + 0x18 + 9;
    pfs0[payload_offset + 0] = 0x11;
    pfs0[payload_offset + 1] = 0x22;
    pfs0[payload_offset + 2] = 0x33;
    pfs0[payload_offset + 3] = 0x44;

    std::vector<std::uint8_t> file_data(SectionOffset, 0);
    file_data.insert(file_data.end(), pfs0.begin(), pfs0.end());

    const auto path =
        std::filesystem::temp_directory_path() /
        "nexora_nca_section_pfs0_test.bin";

    {
        std::ofstream output(path, std::ios::binary);
        if (!output) {
            return Fail("No se pudo crear archivo de prueba") ? 0 : 1;
        }

        output.write(
            reinterpret_cast<const char*>(file_data.data()),
            static_cast<std::streamsize>(file_data.size())
        );

        if (!output) {
            return Fail("No se pudo escribir archivo de prueba") ? 0 : 1;
        }
    }

    bool success = false;

    {
        FileReader file_reader;

        if (!file_reader.Open(path.string())) {
            std::filesystem::remove(path);
            return Fail("No se pudo abrir archivo de prueba") ? 0 : 1;
        }

        NcaSection section;
        section.present = true;
        section.offset = SectionOffset;
        section.size = pfs0.size();

        NcaSectionReader section_reader;

        if (!section_reader.Open(
                file_reader,
                0,
                file_reader.Size(),
                section)) {
            std::filesystem::remove(path);
            return Fail("No se pudo abrir la seccion NCA") ? 0 : 1;
        }

        const Pfs0Result result = ParsePfs0(section_reader);

        if (!result.valid) {
            std::cerr << "Error PFS0: " << result.error << '\n';
            std::filesystem::remove(path);
            return 1;
        }

        if (result.entries.size() != 1) {
            std::filesystem::remove(path);
            return Fail("Cantidad incorrecta de entradas") ? 0 : 1;
        }

        const Pfs0Entry& entry = result.entries[0];

        if (entry.name != "test.bin" ||
            entry.offset != 0 ||
            entry.size != 4) {
            std::filesystem::remove(path);
            return Fail("Metadatos internos incorrectos") ? 0 : 1;
        }

        if (result.data_offset != payload_offset) {
            std::filesystem::remove(path);
            return Fail("Offset de datos incorrecto") ? 0 : 1;
        }

        std::uint8_t payload[4]{};

        if (!section_reader.Read(
                result.data_offset + entry.offset,
                payload,
                sizeof(payload))) {
            std::filesystem::remove(path);
            return Fail("No se pudo leer el payload interno") ? 0 : 1;
        }

        if (payload[0] != 0x11 ||
            payload[1] != 0x22 ||
            payload[2] != 0x33 ||
            payload[3] != 0x44) {
            std::filesystem::remove(path);
            return Fail("Contenido del payload incorrecto") ? 0 : 1;
        }

        success = true;
    }

    std::filesystem::remove(path);

    if (!success) {
        return 1;
    }

    std::cout
        << "NEXORA NCA SECTION PFS0: todas las pruebas superadas\n";

    return 0;
}
