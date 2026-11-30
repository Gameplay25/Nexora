#include "loader/romfs_entry.h"

#include <array>
#include <cstdint>
#include <iostream>

using namespace Nexora::Loader;

namespace {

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

std::array<std::uint8_t, 28> MakeDirectory() {
    std::array<std::uint8_t, 28> data{};

    WriteU32(data.data(), 0xFFFFFFFF);
    WriteU32(data.data() + 4, 0xFFFFFFFF);
    WriteU32(data.data() + 8, 0x20);
    WriteU32(data.data() + 12, 0x40);
    WriteU32(data.data() + 16, 0xFFFFFFFF);
    WriteU32(data.data() + 20, 4);

    data[24] = 't';
    data[25] = 'e';
    data[26] = 's';
    data[27] = 't';

    return data;
}

std::array<std::uint8_t, 36> MakeFile() {
    std::array<std::uint8_t, 36> data{};

    WriteU32(data.data(), 0x10);
    WriteU32(data.data() + 4, 0xFFFFFFFF);
    WriteU64(data.data() + 8, 0x1234);
    WriteU64(data.data() + 16, 0x5678);
    WriteU32(data.data() + 24, 0xFFFFFFFF);
    WriteU32(data.data() + 28, 4);

    data[32] = 'g';
    data[33] = 'a';
    data[34] = 'm';
    data[35] = 'e';

    return data;
}

}

int main() {
    auto directory = MakeDirectory();

    {
        const auto result = ParseRomFsDirectoryEntry(
            directory.data(), directory.size()
        );

        Check(result.valid, "directory entry parsed");
        Check(result.entry.parent == 0xFFFFFFFF,
              "directory parent parsed");
        Check(result.entry.child_directory == 0x20,
              "directory child directory parsed");
        Check(result.entry.child_file == 0x40,
              "directory child file parsed");
        Check(result.entry.name == "test",
              "directory name parsed");
        Check(result.record_size == 28,
              "directory aligned record size");
    }

    Check(
        !ParseRomFsDirectoryEntry(nullptr, 28).valid,
        "null directory data rejected"
    );

    Check(
        !ParseRomFsDirectoryEntry(directory.data(), 23).valid,
        "truncated directory header rejected"
    );

    {
        auto invalid = directory;
        WriteU32(invalid.data() + 20, 100);

        Check(
            !ParseRomFsDirectoryEntry(invalid.data(), invalid.size()).valid,
            "directory name outside record rejected"
        );
    }

    {
        auto invalid = directory;
        invalid[24] = 0;

        Check(
            !ParseRomFsDirectoryEntry(invalid.data(), invalid.size()).valid,
            "directory embedded null rejected"
        );
    }

    {
        auto invalid = directory;
        invalid[24] = 0xFF;

        Check(
            !ParseRomFsDirectoryEntry(invalid.data(), invalid.size()).valid,
            "invalid directory UTF-8 rejected"
        );
    }

    {
        std::array<std::uint8_t, 24> root{};
        WriteU32(root.data() + 20, 0);

        const auto result =
            ParseRomFsDirectoryEntry(root.data(), root.size());

        Check(result.valid, "empty root directory name accepted");
        Check(result.record_size == 24,
              "empty root directory record size");
    }

    auto file = MakeFile();

    {
        const auto result = ParseRomFsFileEntry(
            file.data(), file.size()
        );

        Check(result.valid, "file entry parsed");
        Check(result.entry.parent == 0x10,
              "file parent parsed");
        Check(result.entry.data_offset == 0x1234,
              "file data offset parsed");
        Check(result.entry.data_size == 0x5678,
              "file data size parsed");
        Check(result.entry.name == "game",
              "file name parsed");
        Check(result.record_size == 36,
              "file aligned record size");
    }

    Check(
        !ParseRomFsFileEntry(nullptr, 36).valid,
        "null file data rejected"
    );

    Check(
        !ParseRomFsFileEntry(file.data(), 31).valid,
        "truncated file header rejected"
    );

    {
        auto invalid = file;
        WriteU32(invalid.data() + 28, 100);

        Check(
            !ParseRomFsFileEntry(invalid.data(), invalid.size()).valid,
            "file name outside record rejected"
        );
    }

    {
        auto invalid = file;
        WriteU32(invalid.data() + 28, 0);

        Check(
            !ParseRomFsFileEntry(invalid.data(), invalid.size()).valid,
            "empty file name rejected"
        );
    }

    {
        auto invalid = file;
        invalid[32] = 0xC0;

        Check(
            !ParseRomFsFileEntry(invalid.data(), invalid.size()).valid,
            "invalid file UTF-8 rejected"
        );
    }

    std::cout << (failures == 0
        ? "ROMFS ENTRY: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS ENTRY: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
