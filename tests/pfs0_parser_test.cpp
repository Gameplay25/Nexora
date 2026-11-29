#include "loader/pfs0_parser.h"
#include "loader/file_reader.h"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using Nexora::Loader::ParsePfs0;
using Nexora::Loader::FileReader;

static void Put32(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    std::uint32_t value
) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static void Put64(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    std::uint64_t value
) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static std::vector<std::uint8_t> MakeValidPfs0() {
    std::vector<std::uint8_t> data(0x10 + 0x30 + 13 + 8, 0);

    data[0] = 'P';
    data[1] = 'F';
    data[2] = 'S';
    data[3] = '0';

    Put32(data, 4, 2);
    Put32(data, 8, 13);

    Put64(data, 0x10, 0);
    Put64(data, 0x18, 4);
    Put32(data, 0x20, 0);
    Put64(data, 0x28, 4);

    Put64(data, 0x30, 4);
    Put32(data, 0x38, 6);

    const std::string names = "first.nca";

    for (std::size_t i = 0; i < names.size(); ++i) {
        data[0x40 + i] =
            static_cast<std::uint8_t>(names[i]);
    }

    data[0x40 + 5] = 0;
    data[0x40 + 6] = 's';
    data[0x40 + 7] = 'e';
    data[0x40 + 8] = 'c';
    data[0x40 + 9] = 'o';
    data[0x40 + 10] = 'n';
    data[0x40 + 11] = 'd';
    data[0x40 + 12] = 0;

    return data;
}

int main() {
    const auto valid_data = MakeValidPfs0();
    const auto valid = ParsePfs0(valid_data);

    if (!valid.valid) return 1;
    if (valid.entries.size() != 2) return 2;
    if (valid.entries[0].name != "first") return 3;
    if (valid.entries[0].offset != 0) return 4;
    if (valid.entries[0].size != 4) return 5;
    if (valid.entries[1].name != "second") return 6;
    if (valid.entries[1].offset != 4) return 7;
    if (valid.entries[1].size != 4) return 8;

    std::cout << "PFS0: tabla y nombres: OK\n";

    std::vector<std::uint8_t> short_header(8, 0);
    if (ParsePfs0(short_header).valid) return 9;

    auto bad_magic = valid_data;
    bad_magic[0] = 'X';
    if (ParsePfs0(bad_magic).valid) return 10;

    auto bad_count = valid_data;
    Put32(bad_count, 4, 0xFFFFFFFF);
    if (ParsePfs0(bad_count).valid) return 11;

    auto bad_name = valid_data;
    Put32(bad_name, 0x20, 100);
    if (ParsePfs0(bad_name).valid) return 12;

    auto bad_size = valid_data;
    Put64(bad_size, 0x18, 0xFFFFFFFF);
    if (ParsePfs0(bad_size).valid) return 13;

    auto bad_string_table = valid_data;
    Put32(bad_string_table, 8, 0xFFFFFFFF);
    if (ParsePfs0(bad_string_table).valid) return 14;

    auto unterminated_name = valid_data;

    for (std::size_t i = 0; i < 13; ++i) {
        unterminated_name[0x40 + i] = 'A';
    }

    if (ParsePfs0(unterminated_name).valid) return 15;

    std::cout << "PFS0: rechazo de estructuras invalidas: OK\n";
    std::cout << "PFS0: proteccion de limites: OK\n";

    const char* path = "nexora_pfs0_file_test.bin";
    constexpr std::uint64_t PrefixSize = 5;

    {
        std::ofstream file(path, std::ios::binary);

        if (!file.is_open()) return 16;

        const std::uint8_t prefix[PrefixSize] = {
            0xAA, 0xBB, 0xCC, 0xDD, 0xEE
        };

        file.write(
            reinterpret_cast<const char*>(prefix),
            sizeof(prefix)
        );

        file.write(
            reinterpret_cast<const char*>(valid_data.data()),
            static_cast<std::streamsize>(valid_data.size())
        );

        if (!file) return 17;
    }

    FileReader reader;

    if (!reader.Open(path)) return 18;

    const auto file_result = ParsePfs0(
        reader,
        PrefixSize,
        valid_data.size()
    );

    if (!file_result.valid) return 19;
    if (file_result.data_offset != valid.data_offset) return 20;
    if (file_result.entries.size() != 2) return 21;
    if (file_result.entries[0].name != "first") return 22;
    if (file_result.entries[1].name != "second") return 23;

    std::cout << "PFS0: lectura desde archivo desplazado: OK\n";

    if (ParsePfs0(reader, PrefixSize, valid_data.size() - 1).valid) {
        return 24;
    }

    if (ParsePfs0(reader, reader.Size() + 1, 0).valid) {
        return 25;
    }

    if (ParsePfs0(reader, PrefixSize, reader.Size()).valid) {
        return 26;
    }

    std::cout << "PFS0: limites de region en archivo: OK\n";

    reader.Close();

    if (ParsePfs0(reader, PrefixSize, valid_data.size()).valid) {
        return 27;
    }

    std::remove(path);

    std::cout << "PFS0: rechazo de lector cerrado: OK\n";
    std::cout << "NEXORA PFS0 PARSER: todas las pruebas superadas\n";

    return 0;
}
