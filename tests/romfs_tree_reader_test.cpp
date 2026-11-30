#include "loader/romfs_tree_reader.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_romfs_tree_test.bin";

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

bool CreateFixture(bool directory_cycle = false) {
    std::vector<std::uint8_t> data(0x400, 0);

    // Root directory: metadata offset 0.
    WriteU32(data.data() + 0x70, RomFsInvalidEntry);
    WriteU32(data.data() + 0x74, RomFsInvalidEntry);
    WriteU32(data.data() + 0x78, 0x20);
    WriteU32(data.data() + 0x7C, RomFsInvalidEntry);
    WriteU32(data.data() + 0x80, RomFsInvalidEntry);
    WriteU32(data.data() + 0x84, 0);

    // Child directory "sub": metadata offset 0x20.
    WriteU32(data.data() + 0x90, 0);
    WriteU32(
        data.data() + 0x94,
        directory_cycle ? 0x20 : RomFsInvalidEntry
    );
    WriteU32(data.data() + 0x98, RomFsInvalidEntry);
    WriteU32(data.data() + 0x9C, 0);
    WriteU32(data.data() + 0xA0, RomFsInvalidEntry);
    WriteU32(data.data() + 0xA4, 3);
    data[0xA8] = 's';
    data[0xA9] = 'u';
    data[0xAA] = 'b';

    // File "game" inside the child directory.
    WriteU32(data.data() + 0x100, 0x20);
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

bool OpenReaders(
    FileReader& file,
    NcaSectionReader& section,
    RomFsMetadataReader& metadata
) {
    if (!file.Open(TestPath))
        return false;

    NcaSection info;
    info.offset = 0;
    info.size = 0x400;
    info.present = true;

    if (!section.Open(file, 0, 0x400, info))
        return false;

    return metadata.Open(section, 0, 0x400, MakeHeader());
}

}

int main() {
    Check(CreateFixture(), "tree fixture created");

    FileReader file;
    NcaSectionReader section;
    RomFsMetadataReader metadata;

    Check(
        OpenReaders(file, section, metadata),
        "metadata reader opened"
    );

    RomFsTreeReader tree;

    Check(tree.Open(metadata), "tree reader opened");
    Check(tree.IsOpen(), "tree reader reports open");

    std::vector<std::string> visited;

    RomFsTreeCallbacks callbacks;

    callbacks.on_directory =
        [&visited](
            std::uint32_t offset,
            std::uint32_t,
            const RomFsDirectoryEntry& entry
        ) {
            visited.push_back(
                "D:" + std::to_string(offset) + ":" + entry.name
            );
            return true;
        };

    callbacks.on_file =
        [&visited](
            std::uint32_t offset,
            std::uint32_t parent,
            const RomFsFileEntry& entry
        ) {
            visited.push_back(
                "F:" + std::to_string(offset) + ":" +
                std::to_string(parent) + ":" + entry.name
            );
            return true;
        };

    const auto result = tree.Walk(callbacks);

    Check(result.valid, "tree traversal completed");
    Check(result.directory_count == 2, "two directories visited");
    Check(result.file_count == 1, "one file visited");
    Check(result.entry_count == 3, "three total entries visited");
    Check(visited.size() == 3, "all callbacks invoked");
    Check(
        visited.size() == 3 &&
        visited[0] == "D:0:" &&
        visited[1] == "D:32:sub" &&
        visited[2] == "F:0:32:game",
        "root, child directory and file order verified"
    );

    {
        RomFsTreeLimits limits;
        limits.max_entries = 2;

        const auto limited = tree.Walk({}, limits);

        Check(!limited.valid, "entry limit enforced");
    }

    {
        RomFsTreeLimits limits;
        limits.max_depth = 1;

        const auto limited = tree.Walk({}, limits);

        Check(limited.valid, "depth limit accepts one child level");
    }

    {
        RomFsTreeLimits limits;
        limits.max_depth = 0;

        const auto invalid = tree.Walk({}, limits);

        Check(!invalid.valid, "zero depth limit rejected");
    }

    tree.Close();
    metadata.Close();
    section.Close();
    file.Close();

    // Recreate the fixture with a self-referencing sibling pointer.
    Check(CreateFixture(true), "cyclic fixture created");

    FileReader cyclic_file;
    NcaSectionReader cyclic_section;
    RomFsMetadataReader cyclic_metadata;

    Check(
        OpenReaders(cyclic_file, cyclic_section, cyclic_metadata),
        "cyclic metadata reader opened"
    );

    RomFsTreeReader cyclic_tree;
    Check(cyclic_tree.Open(cyclic_metadata), "cyclic tree reader opened");

    const auto cyclic_result = cyclic_tree.Walk();

    Check(!cyclic_result.valid, "directory sibling cycle rejected");

    cyclic_tree.Close();
    cyclic_metadata.Close();
    cyclic_section.Close();
    cyclic_file.Close();

    std::remove(TestPath);

    std::cout << (failures == 0
        ? "ROMFS TREE READER: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS TREE READER: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
