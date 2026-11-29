#include "loader/hfs0_parser.h"
#include "loader/file_reader.h"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using Nexora::Loader::FileReader;
using Nexora::Loader::ParseHfs0;

static void Put32(std::vector<std::uint8_t>& data,
                  std::size_t offset, std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static void Put64(std::vector<std::uint8_t>& data,
                  std::size_t offset, std::uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

static std::vector<std::uint8_t> MakeValidHfs0() {
    const std::string name = "secure.nca";
    const std::size_t names_size = name.size() + 1;
    const std::size_t data_offset = 0x10 + 0x40 + names_size;

    std::vector<std::uint8_t> data(data_offset + 8, 0);

    data[0] = 'H';
    data[1] = 'F';
    data[2] = 'S';
    data[3] = '0';

    Put32(data, 4, 1);
    Put32(data, 8, static_cast<std::uint32_t>(names_size));

    // Campo reservado: no es un tamaño de hash.
    Put32(data, 0x0C, 0xDEADBEEF);

    const std::size_t entry = 0x10;

    Put64(data, entry, 0);
    Put64(data, entry + 8, 8);
    Put32(data, entry + 16, 0);
    Put32(data, entry + 20, 4);

    // Digest SHA-256 de 32 bytes.
    for (std::size_t i = 0; i < 32; ++i) {
        data[entry + 0x20 + i] =
            static_cast<std::uint8_t>(i + 1);
    }

    for (std::size_t i = 0; i < name.size(); ++i) {
        data[0x50 + i] = static_cast<std::uint8_t>(name[i]);
    }

    data[0x50 + name.size()] = 0;

    for (std::size_t i = 0; i < 8; ++i) {
        data[data_offset + i] =
            static_cast<std::uint8_t>(0xA0 + i);
    }

    return data;
}


static std::vector<std::uint8_t> MakeTwoEntryHfs0(
    std::uint64_t first_offset,
    std::uint64_t first_size,
    std::uint64_t second_offset,
    std::uint64_t second_size
) {
    const std::string names("first.nca\0second.nca\0", 21);
    const std::size_t names_size = names.size();
    const std::size_t data_offset = 0x10 + 2 * 0x40 + names_size;

    std::vector<std::uint8_t> data(data_offset + 16, 0);

    data[0] = 'H';
    data[1] = 'F';
    data[2] = 'S';
    data[3] = '0';

    Put32(data, 4, 2);
    Put32(data, 8, static_cast<std::uint32_t>(names_size));

    const std::size_t first = 0x10;
    const std::size_t second = first + 0x40;

    Put64(data, first, first_offset);
    Put64(data, first + 8, first_size);
    Put32(data, first + 16, 0);
    Put32(data, first + 20, static_cast<std::uint32_t>(first_size));

    Put64(data, second, second_offset);
    Put64(data, second + 8, second_size);
    Put32(data, second + 16, 10);
    Put32(data, second + 20, static_cast<std::uint32_t>(second_size));

    for (std::size_t i = 0; i < names_size; ++i) {
        data[0x90 + i] = static_cast<std::uint8_t>(names[i]);
    }

    return data;
}

int main() {
    const auto valid_data = MakeValidHfs0();
    const char* path = "nexora_hfs0_file_test.bin";

    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return 1;

        file.write(
            reinterpret_cast<const char*>(valid_data.data()),
            static_cast<std::streamsize>(valid_data.size())
        );

        if (!file) return 2;
    }

    FileReader reader;
    if (!reader.Open(path)) return 3;

    const auto valid = ParseHfs0(reader);

    if (!valid.valid) return 4;
    if (valid.entries.size() != 1) return 5;
    if (valid.entries[0].name != "secure.nca") return 6;
    if (valid.entries[0].offset != 0) return 7;
    if (valid.entries[0].size != 8) return 8;
    if (valid.entries[0].hashed_size != 4) return 9;
    if (valid.entries[0].hash.size() != 32) return 10;
    if (valid.entries[0].hash[0] != 1) return 11;
    if (valid.entries[0].hash[31] != 32) return 12;
    if (valid.data_offset != 0x5B) return 13;

    std::cout << "HFS0: estructura y digest SHA-256: OK\n";

    auto bad_magic = valid_data;
    bad_magic[0] = 'X';

    auto bad_count = valid_data;
    Put32(bad_count, 4, 0xFFFFFFFF);

    auto bad_names_size = valid_data;
    Put32(bad_names_size, 8, 0xFFFFFFFF);

    auto bad_name_offset = valid_data;
    Put32(bad_name_offset, 0x20, 100);

    auto bad_file_size = valid_data;
    Put64(bad_file_size, 0x18, 0xFFFFFFFF);

    auto bad_hash_size = valid_data;
    Put32(bad_hash_size, 0x24, 9);

    auto unterminated_name = valid_data;
    unterminated_name[0x50 + 10] = 'X';

    auto empty_name = valid_data;
    empty_name[0x50] = 0;

    const char* invalid_path = "nexora_hfs0_invalid_test.bin";

    auto rejects = [&](const std::vector<std::uint8_t>& data) {
        {
            std::ofstream file(invalid_path, std::ios::binary);
            if (!file.is_open()) return false;
            file.write(
                reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size())
            );
            if (!file) return false;
        }

        FileReader invalid_reader;
        if (!invalid_reader.Open(invalid_path)) return false;

        const bool rejected = !ParseHfs0(invalid_reader).valid;
        invalid_reader.Close();
        std::remove(invalid_path);
        return rejected;
    };

    if (ParseHfs0(reader, 0, 8).valid) return 14;
    if (!rejects(bad_magic)) return 15;
    if (!rejects(bad_count)) return 16;
    if (!rejects(bad_names_size)) return 17;
    if (!rejects(bad_name_offset)) return 18;
    if (!rejects(bad_file_size)) return 19;
    if (!rejects(bad_hash_size)) return 20;
    if (!rejects(unterminated_name)) return 21;
    if (!rejects(empty_name)) return 22;

    std::cout << "HFS0: rechazo de estructuras invalidas: OK\n";

    auto accepts = [&](const std::vector<std::uint8_t>& data) {
        {
            std::ofstream file(invalid_path, std::ios::binary);
            if (!file.is_open()) return false;

            file.write(
                reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size())
            );

            if (!file) return false;
        }

        FileReader test_reader;
        if (!test_reader.Open(invalid_path)) return false;

        const bool accepted = ParseHfs0(test_reader).valid;
        test_reader.Close();
        std::remove(invalid_path);
        return accepted;
    };

    const auto ordered_with_gap = MakeTwoEntryHfs0(0, 4, 8, 4);
    const auto overlapping = MakeTwoEntryHfs0(0, 8, 4, 4);
    const auto out_of_order = MakeTwoEntryHfs0(8, 4, 0, 4);

    if (!accepts(ordered_with_gap)) return 33;
    if (!rejects(overlapping)) return 34;
    if (!rejects(out_of_order)) return 35;

    const auto empty_first = MakeTwoEntryHfs0(0, 0, 0, 4);
    const auto empty_last = MakeTwoEntryHfs0(0, 4, 16, 0);
    const auto empty_both = MakeTwoEntryHfs0(0, 0, 0, 0);
    const auto empty_out_of_bounds = MakeTwoEntryHfs0(0, 4, 17, 0);

    if (!accepts(empty_first)) return 36;
    if (!accepts(empty_last)) return 37;
    if (!accepts(empty_both)) return 38;
    if (!rejects(empty_out_of_bounds)) return 39;

    std::cout << "HFS0: archivos vacios y limites: OK\n";

    std::cout << "HFS0: orden, espacios y solapamientos: OK\n";


    constexpr std::uint64_t PrefixSize = 5;
    const char* shifted_path = "nexora_hfs0_shifted_test.bin";

    {
        std::ofstream file(shifted_path, std::ios::binary);
        if (!file.is_open()) return 23;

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

        if (!file) return 24;
    }

    FileReader shifted_reader;
    if (!shifted_reader.Open(shifted_path)) return 25;

    const auto shifted = ParseHfs0(
        shifted_reader,
        PrefixSize,
        valid_data.size()
    );

    if (!shifted.valid) return 26;
    if (shifted.data_offset != valid.data_offset) return 27;
    if (shifted.entries.size() != 1) return 28;
    if (shifted.entries[0].name != "secure.nca") return 29;

    if (ParseHfs0(
            shifted_reader,
            PrefixSize,
            valid_data.size() - 1
        ).valid) return 30;

    if (ParseHfs0(
            shifted_reader,
            shifted_reader.Size() + 1,
            0
        ).valid) return 31;

    shifted_reader.Close();

    if (ParseHfs0(
            shifted_reader,
            PrefixSize,
            valid_data.size()
        ).valid) return 32;

    std::remove(path);
    std::remove(shifted_path);

    std::cout << "HFS0: offsets y limites de region: OK\n";
    std::cout << "HFS0: rechazo de lector cerrado: OK\n";
    std::cout << "NEXORA HFS0 PARSER: todas las pruebas superadas\n";

    return 0;
}
