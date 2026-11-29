#include "loader/file_reader.h"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

using Nexora::Loader::FileReader;

int main() {
    const char* path = "nexora_file_reader_test.bin";

    {
        std::ofstream file(path, std::ios::binary);

        if (!file.is_open()) return 1;

        const std::uint8_t data[] = {
            0x10, 0x20, 0x30, 0x40,
            0x50, 0x60, 0x70, 0x80
        };

        file.write(
            reinterpret_cast<const char*>(data),
            sizeof(data)
        );

        if (!file) return 2;
    }

    FileReader reader;

    if (!reader.Open(path)) return 3;
    if (!reader.IsOpen()) return 4;
    if (reader.Size() != 8) return 5;

    std::uint8_t buffer[3] = {};

    if (!reader.Read(2, buffer, 3)) return 6;

    if (buffer[0] != 0x30 ||
        buffer[1] != 0x40 ||
        buffer[2] != 0x50) {
        return 7;
    }

    std::cout << "FileReader: lectura por offset: OK\n";

    std::vector<std::uint8_t> block;

    if (!reader.Read(4, 4, block)) return 8;
    if (block.size() != 4) return 9;
    if (block[0] != 0x50 || block[3] != 0x80) return 10;

    std::cout << "FileReader: lectura por bloques: OK\n";

    if (reader.Read(7, buffer, 2)) return 11;
    if (reader.Read(9, buffer, 1)) return 12;
    if (reader.Read(0, nullptr, 1)) return 13;

    std::cout << "FileReader: rechazo de lecturas fuera de limites: OK\n";

    if (!reader.Read(8, buffer, 0)) return 14;

    if (reader.Read(0, 9, block)) return 15;
    if (!block.empty()) return 16;

    std::cout << "FileReader: lecturas vacias y errores: OK\n";

    reader.Close();

    if (reader.IsOpen()) return 17;
    if (reader.Size() != 0) return 18;
    if (reader.Read(0, buffer, 1)) return 19;

    if (reader.Open("archivo_que_no_existe_nexora.bin")) return 20;

    std::remove(path);

    std::cout << "FileReader: cierre y archivos inexistentes: OK\n";
    std::cout << "NEXORA FILE READER: todas las pruebas superadas\n";

    return 0;
}
