#include "loader/romfs_metadata_reader.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_romfs_metadata_test.bin";

int failures = 0;

void Check(bool condition, const char* name) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << name << '\n';
    } else {
        std::cout << "PASS: " << name << '\n';
    }
}

void WriteU32(std::uint8_t* p, std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i)
        p[i] = static_cast<std::uint8_t>(value >> (i * 8));
}

void WriteU64(std::uint8_t* p, std::uint64_t value) {
    WriteU32(p, static_cast<std::uint32_t>(value));
    WriteU32(p + 4, static_cast<std::uint32_t>(value >> 32));
}

bool CreateFixture() {
    std::vector<std::uint8_t> data(0x400, 0);

    // Root directory record at level offset 0x70.
    WriteU32(data.data() + 0x70, RomFsInvalidEntry);
    WriteU32(data.data() + 0x74, RomFsInvalidEntry);
    WriteU32(data.data() + 0x78, RomFsInvalidEntry);
    WriteU32(data.data() + 0x7C, 0);
    WriteU32(data.data() + 0x80, RomFsInvalidEntry);
    WriteU32(data.data() + 0x84, 0);

    // File record at level offset 0x100.
    WriteU32(data.data() + 0x100, 0);
    WriteU32(data.data() + 0x104, RomFsInvalidEntry);
    WriteU64(data.data() + 0x108, 0x10);
    WriteU64(data.data() + 0x110, 0x20);
    WriteU32(data.data() + 0x118, RomFsInvalidEntry);
    WriteU32(data.data() + 0x11C, 4);

    data[0x120] = 'g';
    data[0x121] = 'a';
    data[0x122] = 'm';
    data[0x123] = 'e';

    std::ofstream file(TestPath, std::ios::binary | std::ios::trunc);

    if (!file.is_open())
        return false;

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );

    return file.good();
}

RomFsHeaderInfo MakeHeader() {
    RomFsHeaderInfo header;

    header.header_size = RomFsHeaderSize;

    header.dir_hash_table_offset = 0x50;
    header.dir_hash_table_size = 0x20;

    header.dir_meta_table_offset = 0x70;
    header.dir_meta_table_size = 0x80;

    header.file_hash_table_offset = 0xF0;
    header.file_hash_table_size = 0x10;

    header.file_meta_table_offset = 0x100;
    header.file_meta_table_size = 0x80;

    header.data_offset = 0x180;

    return header;
}

}

int main() {
    Check(CreateFixture(), "metadata fixture created");

    FileReader file;

    Check(file.Open(TestPath), "fixture opened");

    NcaSection section_info;
    section_info.offset = 0;
    section_info.size = 0x400;
    section_info.present = true;

    NcaSectionReader section;

    Check(
        section.Open(file, 0, 0x400, section_info),
        "section reader opened"
    );

    RomFsMetadataReader reader;
    const auto header = MakeHeader();

    Check(
        reader.Open(section, 0, 0x400, header),
        "RomFS metadata reader opened"
    );

    Check(reader.IsOpen(), "metadata reader reports open");

    {
        const auto root = reader.ReadDirectoryEntry(0);

        Check(root.valid, "root directory entry read");
        Check(root.entry.name.empty(), "root directory name is empty");
        Check(root.entry.child_file == 0,
              "root child file reference parsed");
        Check(root.record_size == 24,
              "root directory record size preserved");
    }

    {
        const auto entry = reader.ReadFileEntry(0);

        Check(entry.valid, "file metadata entry read");
        Check(entry.entry.name == "game", "file name read");
        Check(entry.entry.data_offset == 0x10,
              "file data offset read");
        Check(entry.entry.data_size == 0x20,
              "file data size read");
        Check(entry.record_size == 36,
              "file record size preserved");
    }

    Check(
        !reader.ReadDirectoryEntry(1).valid,
        "unaligned directory offset rejected"
    );

    Check(
        !reader.ReadDirectoryEntry(0x80).valid,
        "directory offset at table boundary rejected"
    );

    Check(
        !reader.ReadFileEntry(0x80).valid,
        "file offset at table boundary rejected"
    );

    {
        auto invalid = header;
        invalid.dir_meta_table_size = 0x1000;

        RomFsMetadataReader bad;
        Check(
            !bad.Open(section, 0, 0x400, invalid),
            "metadata table outside level rejected"
        );
    }

    {
        auto invalid = header;
        invalid.data_offset = 0x150;

        RomFsMetadataReader bad;
        Check(
            !bad.Open(section, 0, 0x400, invalid),
            "data area overlapping metadata rejected"
        );
    }

    {
        auto invalid = header;
        invalid.file_meta_table_offset = 0x120;

        RomFsMetadataReader bad;
        Check(
            !bad.Open(section, 0, 0x400, invalid),
            "overlapping metadata tables rejected"
        );
    }

    {
        auto invalid = header;
        invalid.dir_meta_table_offset = 0x70;
        invalid.dir_meta_table_size = 0x80;

        RomFsMetadataReader bad;
        Check(
            !bad.Open(section, 0x3F0, 0x40, invalid),
            "IVFC level outside section rejected"
        );
    }

    {
        // The file's parent points beyond the directory metadata table.
        std::array<std::uint8_t, 4> invalid_parent{};
        WriteU32(invalid_parent.data(), 0x100);

        file.Close();

        std::ofstream output(TestPath, std::ios::binary | std::ios::in);
        output.seekp(0x100);
        output.write(
            reinterpret_cast<const char*>(invalid_parent.data()),
            invalid_parent.size()
        );
        output.close();

        Check(file.Open(TestPath), "fixture reopened for invalid reference");

        NcaSectionReader changed;
        Check(
            changed.Open(file, 0, 0x400, section_info),
            "changed section opened"
        );

        RomFsMetadataReader changed_reader;
        Check(
            changed_reader.Open(changed, 0, 0x400, header),
            "changed metadata reader opened"
        );

        Check(
            !changed_reader.ReadFileEntry(0).valid,
            "invalid parent reference rejected"
        );
    }

    reader.Close();
    section.Close();
    file.Close();

    std::remove(TestPath);

    std::cout << (failures == 0
        ? "ROMFS METADATA READER: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS METADATA READER: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
