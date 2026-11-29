#include "loader/partition_fs_inspector.h"
#include "loader/file_reader.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_partition_fs_test.bin";

void Put32(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    std::uint32_t value
) {
    for (unsigned int i = 0; i < 4; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

void Put64(
    std::vector<std::uint8_t>& data,
    std::size_t offset,
    std::uint64_t value
) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[offset + i] =
            static_cast<std::uint8_t>(value >> (i * 8));
    }
}

std::vector<std::uint8_t> MakePfs0() {
    const std::string name = "main.nca";
    constexpr std::size_t HeaderSize = 0x10;
    constexpr std::size_t EntrySize = 0x18;
    const std::size_t data_offset =
        HeaderSize + EntrySize + name.size() + 1;

    std::vector<std::uint8_t> data(data_offset + 4, 0);

    data[0] = 'P';
    data[1] = 'F';
    data[2] = 'S';
    data[3] = '0';

    Put32(data, 4, 1);
    Put32(data, 8, static_cast<std::uint32_t>(name.size() + 1));

    Put64(data, 0x10, 0);
    Put64(data, 0x18, 4);
    Put32(data, 0x20, 0);
    Put32(data, 0x24, 0);

    for (std::size_t i = 0; i < name.size(); ++i) {
        data[HeaderSize + EntrySize + i] =
            static_cast<std::uint8_t>(name[i]);
    }

    data[data_offset] = 0x11;
    data[data_offset + 1] = 0x22;
    data[data_offset + 2] = 0x33;
    data[data_offset + 3] = 0x44;

    return data;
}

NcaFsHeaderResult MakePartitionFsHeader() {
    NcaFsHeaderResult header;
    header.valid = true;
    header.info.supported = true;
    header.info.fs_type = NcaFsType::PartitionFs;
    header.info.encryption_type = NcaFsEncryptionType::None;
    header.info.hash_type = NcaFsHashType::HierarchicalSha256;
    return header;
}

bool WriteFile(const std::vector<std::uint8_t>& data) {
    std::ofstream file(
        TestPath,
        std::ios::binary | std::ios::trunc
    );

    if (!file.is_open()) {
        return false;
    }

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );

    return file.good();
}

bool Check(bool condition, const char* name) {
    std::cout << (condition ? "OK: " : "FALLO: ")
              << name << '\n';
    return condition;
}

bool OpenSection(
    FileReader& file,
    NcaSectionReader& section_reader
) {
    NcaSection section;
    section.offset = 0;
    section.size = file.Size();
    section.present = true;

    return section_reader.Open(
        file,
        0,
        file.Size(),
        section
    );
}

bool RunTests() {
    auto pfs0 = MakePfs0();

    if (!WriteFile(pfs0)) {
        return false;
    }

    FileReader file;

    if (!file.Open(TestPath)) {
        std::remove(TestPath);
        return false;
    }

    NcaSectionReader reader;

    if (!OpenSection(file, reader)) {
        file.Close();
        std::remove(TestPath);
        return false;
    }

    bool passed = true;
    auto header = MakePartitionFsHeader();

    const auto valid = InspectPartitionFs(reader, header);

    passed &= Check(
        valid.success,
        "PartitionFS plaintext valido"
    );

    passed &= Check(
        valid.pfs0.entries.size() == 1 &&
        valid.pfs0.entries[0].name == "main.nca" &&
        valid.pfs0.entries[0].size == 4,
        "entradas PFS0 conservadas"
    );

    passed &= Check(
        valid.pfs0.data_offset + valid.pfs0.entries[0].offset
            + valid.pfs0.entries[0].size <= reader.Size(),
        "rangos de archivo dentro de la seccion"
    );

    auto romfs = header;
    romfs.info.fs_type = NcaFsType::RomFs;

    const auto romfs_result = InspectPartitionFs(reader, romfs);

    passed &= Check(
        !romfs_result.success &&
        romfs_result.error.find("PartitionFS") != std::string::npos,
        "rechazo de RomFS"
    );

    auto encrypted = header;
    encrypted.info.encryption_type = NcaFsEncryptionType::AesCtr;

    const auto encrypted_result =
        InspectPartitionFs(reader, encrypted);

    passed &= Check(
        !encrypted_result.success &&
        encrypted_result.error.find("encryption") != std::string::npos,
        "rechazo de AES-CTR no implementado"
    );

    auto invalid = header;
    invalid.valid = false;
    invalid.error = "Header de prueba invalido";

    const auto invalid_result = InspectPartitionFs(reader, invalid);

    passed &= Check(
        !invalid_result.success &&
        invalid_result.error == "Header de prueba invalido",
        "rechazo de FS Header invalido"
    );

    auto unsupported = header;
    unsupported.info.supported = false;

    const auto unsupported_result =
        InspectPartitionFs(reader, unsupported);

    passed &= Check(
        !unsupported_result.success,
        "rechazo de valores FS Header no soportados"
    );

    reader.Close();

    const auto closed_result = InspectPartitionFs(reader, header);

    passed &= Check(
        !closed_result.success &&
        closed_result.error.find("not open") != std::string::npos,
        "rechazo de section reader cerrado"
    );

    auto corrupt = pfs0;
    corrupt[0] = 'X';

    if (!WriteFile(corrupt)) {
        file.Close();
        std::remove(TestPath);
        return false;
    }

    file.Close();

    if (!file.Open(TestPath)) {
        std::remove(TestPath);
        return false;
    }

    if (!OpenSection(file, reader)) {
        file.Close();
        std::remove(TestPath);
        return false;
    }

    const auto corrupt_result = InspectPartitionFs(reader, header);

    passed &= Check(
        !corrupt_result.success,
        "rechazo de PFS0 corrupto"
    );

    reader.Close();
    file.Close();
    std::remove(TestPath);

    return passed;
}

}

int main() {
    if (!RunTests()) {
        return 1;
    }

    std::cout
        << "NEXORA PARTITION FS INSPECTOR: "
        << "todas las pruebas superadas\n";

    return 0;
}
