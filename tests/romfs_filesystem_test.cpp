#include "loader/romfs_filesystem.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_romfs_filesystem_test.bin";

int failures = 0;

void Check(bool condition, const char* name) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << name << '\n';
    } else {
        std::cout << "PASS: " << name << '\n';
    }
}

void WriteU32(std::vector<std::uint8_t>& data,
              std::size_t offset,
              std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}

void WriteU64(std::vector<std::uint8_t>& data,
              std::size_t offset,
              std::uint64_t value) {
    for (unsigned i = 0; i < 8; ++i)
        data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}

bool CreateFixture() {
    std::vector<std::uint8_t> data(0x200, 0);

    // Root directory at dir metadata offset 0.
    WriteU32(data, 0x50, RomFsInvalidEntry);
    WriteU32(data, 0x54, RomFsInvalidEntry);
    WriteU32(data, 0x58, 0x18);
    WriteU32(data, 0x5C, RomFsInvalidEntry);
    WriteU32(data, 0x60, RomFsInvalidEntry);
    WriteU32(data, 0x64, 0);

    // Child directory "data" at offset 0x18.
    WriteU32(data, 0x68, 0);
    WriteU32(data, 0x6C, RomFsInvalidEntry);
    WriteU32(data, 0x70, RomFsInvalidEntry);
    WriteU32(data, 0x74, 0);
    WriteU32(data, 0x78, RomFsInvalidEntry);
    WriteU32(data, 0x7C, 4);

    data[0x80] = 'd';
    data[0x81] = 'a';
    data[0x82] = 't';
    data[0x83] = 'a';

    // File "test" inside directory "data".
    WriteU32(data, 0x88, 0x18);
    WriteU32(data, 0x8C, RomFsInvalidEntry);
    WriteU64(data, 0x90, 0);
    WriteU64(data, 0x98, 4);
    WriteU32(data, 0xA0, RomFsInvalidEntry);
    WriteU32(data, 0xA4, 4);

    data[0xA8] = 't';
    data[0xA9] = 'e';
    data[0xAA] = 's';
    data[0xAB] = 't';

    data[0xB0] = 'N';
    data[0xB1] = 'E';
    data[0xB2] = 'X';
    data[0xB3] = 'O';

    std::ofstream file(TestPath, std::ios::binary | std::ios::trunc);

    if (!file.is_open())
        return false;

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );

    return file.good();
}

bool OpenSection(FileReader& file, NcaSectionReader& section) {
    if (!file.Open(TestPath))
        return false;

    NcaSection info;
    info.offset = 0;
    info.size = 0x200;
    info.present = true;

    return section.Open(file, 0, 0x200, info);
}

RomFsHeaderInfo MakeHeader() {
    RomFsHeaderInfo header;

    header.header_size = RomFsHeaderSize;

    header.dir_hash_table_offset = 0;
    header.dir_hash_table_size = 0;

    header.dir_meta_table_offset = 0x50;
    header.dir_meta_table_size = 0x34;

    header.file_hash_table_offset = 0;
    header.file_hash_table_size = 0;

    header.file_meta_table_offset = 0x88;
    header.file_meta_table_size = 0x24;

    header.data_offset = 0xB0;

    return header;
}

}

int main() {
    Check(CreateFixture(), "filesystem fixture created");

    FileReader file;
    NcaSectionReader section;

    Check(OpenSection(file, section), "section opened");

    RomFsFilesystem filesystem;

    const auto opened = filesystem.Open(
        section,
        0,
        0x200,
        MakeHeader()
    );

    Check(opened.success, "filesystem opened");
    Check(filesystem.IsOpen(), "filesystem reports open");
    Check(opened.directory_count == 2, "directory count correct");
    Check(opened.file_count == 1, "file count correct");
    Check(opened.index_bytes > 0, "index memory accounted");

    Check(filesystem.Exists("/"), "root path exists");
    Check(filesystem.Exists("romfs:/data"), "directory path exists");
    Check(filesystem.Exists("data/test"), "file path exists");
    Check(filesystem.IsDirectory("romfs:/data"), "directory identified");
    Check(!filesystem.IsDirectory("data/test"), "file not identified as directory");
    Check(filesystem.FileSize("data/test") == 4, "file size resolved");
    Check(filesystem.FileSize("data") == 0, "directory has no file size");

    Check(!filesystem.Exists("data/missing"), "missing path rejected");
    Check(!filesystem.Exists("../escape"), "parent traversal rejected");
    Check(!filesystem.Exists("data/./test"), "dot segment rejected");
    Check(!filesystem.Exists("data\\\\test"), "backslash rejected");
    Check(!filesystem.Exists("data//test"), "repeated separator rejected");
    Check(!filesystem.Exists("romfs:data/test"), "malformed scheme rejected");
    Check(filesystem.Exists("data/test/"), "trailing directory separator normalized");

    {
        RomFsFileReader reader;

        Check(
            filesystem.OpenFile("romfs:/data/test", reader),
            "file opened by normalized path"
        );

        std::array<std::uint8_t, 4> content{};

        Check(
            reader.Read(0, content.data(), content.size()),
            "file content read"
        );

        Check(
            content[0] == 'N' &&
            content[1] == 'E' &&
            content[2] == 'X' &&
            content[3] == 'O',
            "file content matches fixture"
        );

        Check(
            !filesystem.OpenFile("data", reader),
            "directory cannot be opened as file"
        );

        Check(
            !reader.IsOpen(),
            "failed open leaves reader closed"
        );
    }

    {
        RomFsFilesystem limited;

        RomFsFilesystemLimits limits;
        limits.max_index_bytes = 1;

        const auto result = limited.Open(
            section,
            0,
            0x200,
            MakeHeader(),
            limits
        );

        Check(!result.success, "index memory limit enforced");
        Check(!limited.IsOpen(), "failed index leaves filesystem closed");
    }

    {
        RomFsFilesystem limited;

        RomFsFilesystemLimits limits;
        limits.max_entries = 1;

        const auto result = limited.Open(
            section,
            0,
            0x200,
            MakeHeader(),
            limits
        );

        Check(!result.success, "tree entry limit enforced");
    }

    filesystem.Close();

    Check(!filesystem.IsOpen(), "filesystem closes");
    Check(!filesystem.Exists("data/test"), "closed filesystem rejects lookup");

    section.Close();
    file.Close();

    std::remove(TestPath);

    std::cout << (failures == 0
        ? "ROMFS FILESYSTEM: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS FILESYSTEM: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
