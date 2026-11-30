#include "loader/romfs_file_reader.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestPath = "nexora_romfs_file_test.bin";

int failures = 0;

void Check(bool condition, const char* name) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << name << '\n';
    } else {
        std::cout << "PASS: " << name << '\n';
    }
}

bool CreateFixture() {
    std::vector<std::uint8_t> data(0x400, 0);

    for (std::size_t i = 0; i < 0x20; ++i)
        data[0x190 + i] = static_cast<std::uint8_t>(i + 1);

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
    header.data_offset = 0x180;
    return header;
}

RomFsFileEntry MakeEntry() {
    RomFsFileEntry entry;
    entry.parent = 0;
    entry.data_offset = 0x10;
    entry.data_size = 0x20;
    entry.name = "game";
    return entry;
}

bool OpenSection(FileReader& file, NcaSectionReader& section) {
    if (!file.Open(TestPath))
        return false;

    NcaSection info;
    info.offset = 0;
    info.size = 0x400;
    info.present = true;

    return section.Open(file, 0, 0x400, info);
}

}

int main() {
    Check(CreateFixture(), "file fixture created");

    FileReader file;
    NcaSectionReader section;

    Check(OpenSection(file, section), "NCA section opened");

    RomFsFileReader reader;

    Check(
        reader.Open(section, 0, 0x400, MakeHeader(), MakeEntry()),
        "RomFS file reader opened"
    );

    Check(reader.IsOpen(), "file reader reports open");
    Check(reader.Size() == 0x20, "file size preserved");

    {
        std::array<std::uint8_t, 8> buffer{};

        Check(
            reader.Read(4, buffer.data(), buffer.size()),
            "range read succeeds"
        );

        bool correct = true;

        for (std::size_t i = 0; i < buffer.size(); ++i) {
            if (buffer[i] != i + 5)
                correct = false;
        }

        Check(correct, "range contains expected bytes");
    }

    {
        std::vector<std::uint8_t> output;

        Check(
            reader.Read(0x10, 8, output),
            "vector range read succeeds"
        );

        Check(output.size() == 8, "vector range size correct");
        Check(
            output.size() == 8 && output[0] == 17 &&
            output[7] == 24,
            "vector range contents correct"
        );
    }

    {
        std::array<std::uint8_t, 4> buffer{};

        Check(
            !reader.Read(0x1F, buffer.data(), buffer.size()),
            "read beyond file rejected"
        );

        Check(
            !reader.Read(0x21, buffer.data(), 1),
            "offset beyond file rejected"
        );
    }

    {
        std::vector<std::uint8_t> output{1, 2, 3};

        Check(
            !reader.Read(0x1F, 4, output),
            "invalid vector range rejected"
        );

        Check(output.empty(), "failed vector read clears output");
    }

    {
        Check(
            reader.Read(0x20, nullptr, 0),
            "zero length read at EOF accepted"
        );

        Check(
            !reader.Read(0, nullptr, 1),
            "null destination rejected"
        );
    }

    {
        auto invalid = MakeEntry();
        invalid.data_offset = 0x1000;

        RomFsFileReader bad;

        Check(
            !bad.Open(section, 0, 0x400, MakeHeader(), invalid),
            "file offset outside data region rejected"
        );
    }

    {
        auto invalid = MakeEntry();
        invalid.data_offset = 0x270;
        invalid.data_size = 0x20;

        RomFsFileReader bad;

        Check(
            !bad.Open(section, 0, 0x400, MakeHeader(), invalid),
            "file range outside data region rejected"
        );
    }

    {
        auto invalid = MakeHeader();
        invalid.data_offset = 0x500;

        RomFsFileReader bad;

        Check(
            !bad.Open(section, 0, 0x400, invalid, MakeEntry()),
            "data offset outside level rejected"
        );
    }

    {
        RomFsFileReader bad;

        Check(
            !bad.Open(section, 0x3F0, 0x40, MakeHeader(), MakeEntry()),
            "level outside section rejected"
        );
    }

    reader.Close();

    Check(!reader.IsOpen(), "reader closes correctly");
    Check(reader.Size() == 0, "closed reader reports zero size");
    Check(!reader.Read(0, nullptr, 0), "closed reader rejects reads");

    section.Close();
    file.Close();

    std::remove(TestPath);

    std::cout << (failures == 0
        ? "ROMFS FILE READER: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS FILE READER: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
