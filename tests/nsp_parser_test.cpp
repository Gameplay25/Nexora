#include "loader/nsp_parser.h"
#include "loader/file_reader.h"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using Nexora::Loader::FileReader;
using Nexora::Loader::ParseNsp;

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

static std::vector<std::uint8_t> MakePackage() {
    const char names[] = "game.NCA\0metadata.bin\0tiny.nca\0";
    const std::size_t names_size = sizeof(names) - 1;

    const std::size_t data_offset =
        0x10 + 3 * 0x18 + names_size;

    std::vector<std::uint8_t> data(
        data_offset + 0x204 + 4 + 2,
        0
    );

    data[0] = 'P';
    data[1] = 'F';
    data[2] = 'S';
    data[3] = '0';

    Put32(data, 4, 3);
    Put32(data, 8, static_cast<std::uint32_t>(names_size));

    const std::uint64_t first_size = 0x204;
    const std::uint64_t second_size = 4;
    const std::uint64_t third_size = 2;

    Put64(data, 0x10, 0);
    Put64(data, 0x18, first_size);
    Put32(data, 0x20, 0);

    Put64(data, 0x28, first_size);
    Put64(data, 0x30, second_size);
    Put32(data, 0x38, 9);

    Put64(data, 0x40, first_size + second_size);
    Put64(data, 0x48, third_size);
    Put32(data, 0x50, 22);

    for (std::size_t i = 0; i < names_size; ++i) {
        data[0x58 + i] =
            static_cast<std::uint8_t>(names[i]);
    }

    data[data_offset + 0x200] = 'N';
    data[data_offset + 0x201] = 'C';
    data[data_offset + 0x202] = 'A';
    data[data_offset + 0x203] = '3';

    data[data_offset + first_size + 0] = 0x11;
    data[data_offset + first_size + 1] = 0x22;
    data[data_offset + first_size + 2] = 0x33;
    data[data_offset + first_size + 3] = 0x44;

    return data;
}

int main() {
    const auto package = MakePackage();

    const char* path = "nexora_nsp_parser_test.bin";
    constexpr std::uint64_t PrefixSize = 7;

    {
        std::ofstream file(path, std::ios::binary);

        if (!file.is_open()) return 1;

        const std::uint8_t prefix[PrefixSize] = {
            0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFA, 0xFB
        };

        file.write(
            reinterpret_cast<const char*>(prefix),
            sizeof(prefix)
        );

        file.write(
            reinterpret_cast<const char*>(package.data()),
            static_cast<std::streamsize>(package.size())
        );

        if (!file) return 2;
    }

    FileReader reader;

    if (!reader.Open(path)) return 3;

    const auto result = ParseNsp(
        reader,
        PrefixSize,
        package.size()
    );

    if (!result.valid) {
        std::cerr << "NSP invalido: " << result.error << '\n';
        return 4;
    }

    if (result.pfs0_offset != PrefixSize) return 5;
    if (result.package_size != package.size()) return 6;
    if (result.nca_files.size() != 2) return 7;

    if (result.nca_files[0].name != "game.NCA") return 8;
    if (result.nca_files[0].offset !=
        PrefixSize + result.pfs0.data_offset) return 9;
    if (result.nca_files[0].size != 0x204) return 10;

    if (result.nca_files[1].name != "tiny.nca") return 11;
    if (result.nca_files[1].offset !=
        PrefixSize + result.pfs0.data_offset + 0x208) return 12;
    if (result.nca_files[1].size != 2) return 13;

    std::cout << "NSP: lectura desplazada y offsets absolutos: OK\n";
    std::cout << "NSP: extension NCA sin distinguir mayusculas: OK\n";
    std::cout << "NSP: conserva NCA demasiado pequeno: OK\n";

    const char* signature_path = "nexora_nsp_signature_test.bin";

    {
        std::vector<std::uint8_t> signature_package = package;

        const std::size_t name_offset = 0x58;
        const std::string replacement = "game.bin";

        for (std::size_t i = 0; i < replacement.size(); ++i) {
            signature_package[name_offset + i] =
                static_cast<std::uint8_t>(replacement[i]);
        }

        for (std::size_t i = 0; i < 8; ++i) signature_package[name_offset + 22 + i] = static_cast<std::uint8_t>("tiny.bin"[i]);
        std::ofstream file(signature_path, std::ios::binary);

        if (!file.is_open()) return 14;

        file.write(
            reinterpret_cast<const char*>(signature_package.data()),
            static_cast<std::streamsize>(signature_package.size())
        );

        if (!file) return 15;
    }

    FileReader signature_reader;

    if (!signature_reader.Open(signature_path)) return 16;

    const auto signature_result = ParseNsp(signature_reader);

    if (!signature_result.valid) return 17;
    if (signature_result.nca_files.size() != 1) return 18;
    if (signature_result.nca_files[0].name != "game.bin") return 19;

    std::cout << "NSP: deteccion NCA por firma: OK\n";

    if (ParseNsp(reader, PrefixSize, package.size() - 1).valid) {
        return 20;
    }

    if (ParseNsp(reader, reader.Size() + 1, 0).valid) {
        return 21;
    }

    if (ParseNsp(reader, PrefixSize, reader.Size()).valid) {
        return 22;
    }

    std::cout << "NSP: proteccion de limites: OK\n";

    const char* no_nca_path = "nexora_nsp_no_nca_test.bin";

    {
        std::vector<std::uint8_t> no_nca = package;

        no_nca[0x58] = 'd';
        no_nca[0x59] = 'a';
        no_nca[0x5A] = 't';
        no_nca[0x5B] = 'a';
        no_nca[0x5C] = '.';
        no_nca[0x5D] = 'b';
        no_nca[0x5E] = 'i';
        no_nca[0x5F] = 'n';

        const std::size_t second_name = 0x58 + 9;
        no_nca[second_name] = 'o';

        for (std::size_t i = 0; i < 8; ++i) no_nca[0x58 + 22 + i] = static_cast<std::uint8_t>("tiny.bin"[i]);
        const std::size_t payload_offset = package.size() - 0x204 - 4 - 2;
        no_nca[payload_offset + 0x200] = 0;
        no_nca[payload_offset + 0x201] = 0;
        no_nca[payload_offset + 0x202] = 0;
        no_nca[payload_offset + 0x203] = 0;
        std::ofstream file(no_nca_path, std::ios::binary);

        if (!file.is_open()) return 23;

        file.write(
            reinterpret_cast<const char*>(no_nca.data()),
            static_cast<std::streamsize>(no_nca.size())
        );

        if (!file) return 24;
    }

    FileReader no_nca_reader;

    if (!no_nca_reader.Open(no_nca_path)) return 25;

    if (ParseNsp(no_nca_reader).valid) return 26;

    std::cout << "NSP: rechazo de paquete sin NCA: OK\n";

    reader.Close();

    if (ParseNsp(reader, PrefixSize, package.size()).valid) {
        return 27;
    }

    std::cout << "NSP: rechazo de lector cerrado: OK\n";

    std::remove(path);
    std::remove(signature_path);
    std::remove(no_nca_path);

    std::cout << "NEXORA NSP PARSER: todas las pruebas superadas\n";

    return 0;
}
