#include "loader/nca_section_reader.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_section_reader_test.bin";

bool CreateFile() {
    std::ofstream file(TestPath, std::ios::binary | std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    for (std::uint32_t i = 0; i < 0x500; ++i) {
        const std::uint8_t value =
            static_cast<std::uint8_t>(i & 0xFF);
        file.write(reinterpret_cast<const char*>(&value), 1);
    }

    return file.good();
}

bool Check(bool condition, const char* name) {
    std::cout << (condition ? "OK: " : "FALLO: ")
              << name << '\n';
    return condition;
}

bool RunTests() {
    if (!CreateFile()) {
        return false;
    }

    FileReader file;
    if (!file.Open(TestPath)) {
        return false;
    }

    NcaSection section;
    section.offset = 0x200;
    section.size = 0x100;
    section.present = true;

    NcaSectionReader reader;

    bool passed = true;

    passed &= Check(
        reader.Open(file, 0x100, 0x400, section),
        "apertura de seccion valida"
    );

    passed &= Check(
        reader.IsOpen() && reader.Size() == 0x100,
        "tamano de seccion"
    );

    std::vector<std::uint8_t> data;

    const bool read_ok = reader.Read(0x10, 16, data);

    bool contents_ok = read_ok && data.size() == 16;

    for (std::size_t i = 0; contents_ok && i < data.size(); ++i) {
        contents_ok = data[i] ==
            static_cast<std::uint8_t>((0x310 + i) & 0xFF);
    }

    passed &= Check(contents_ok, "lectura por offset relativo");

    passed &= Check(
        !reader.Read(0xF8, 16, data) && data.empty(),
        "rechazo de lectura fuera de la seccion"
    );

    std::uint8_t buffer[8]{};

    passed &= Check(
        reader.Read(0xF8, buffer, 8),
        "lectura hasta el ultimo byte de la seccion"
    );

    passed &= Check(
        !reader.Read(0x100, buffer, 1),
        "rechazo del limite final"
    );

    NcaSection invalid = section;
    invalid.offset = 0x3F0;
    invalid.size = 0x20;

    passed &= Check(
        !reader.Open(file, 0x100, 0x400, invalid) &&
        !reader.IsOpen(),
        "rechazo de seccion fuera del NCA"
    );

    passed &= Check(
        !reader.Open(file, 0x400, 0x200, section),
        "rechazo de NCA fuera del archivo"
    );

    passed &= Check(
        !reader.Open(file, 0x100, 0x400, NcaSection{}),
        "rechazo de seccion ausente"
    );

    reader.Close();

    passed &= Check(
        !reader.IsOpen() && reader.Size() == 0,
        "cierre y limpieza del lector"
    );

    file.Close();
    std::remove(TestPath);

    return passed;
}

}

int main() {
    if (!RunTests()) {
        return 1;
    }

    std::cout << "NEXORA NCA SECTION READER: "
                 "todas las pruebas superadas\n";
    return 0;
}
