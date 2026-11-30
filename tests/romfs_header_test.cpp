#include "loader/romfs_header.h"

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

void WriteU64(std::uint8_t* data, std::uint64_t value) {
    for (unsigned int i = 0; i < 8; ++i) {
        data[i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

std::array<std::uint8_t, RomFsHeaderSize> MakeHeader() {
    std::array<std::uint8_t, RomFsHeaderSize> data{};

    WriteU64(data.data(), 0x50);

    WriteU64(data.data() + 0x08, 0x50);
    WriteU64(data.data() + 0x10, 0x100);

    WriteU64(data.data() + 0x18, 0x150);
    WriteU64(data.data() + 0x20, 0x100);

    WriteU64(data.data() + 0x28, 0x250);
    WriteU64(data.data() + 0x30, 0x100);

    WriteU64(data.data() + 0x38, 0x350);
    WriteU64(data.data() + 0x40, 0x100);

    WriteU64(data.data() + 0x48, 0x450);

    return data;
}

}

int main() {
    auto data = MakeHeader();

    {
        const auto result = ParseRomFsHeader(
            data.data(), data.size(), 0x2000
        );

        Check(result.valid, "valid RomFS header parsed");
        Check(result.info.header_size == 0x50, "header size preserved");
        Check(
            result.info.dir_meta_table_offset == 0x150,
            "directory metadata offset parsed"
        );
        Check(
            result.info.file_hash_table_size == 0x100,
            "file hash table size parsed"
        );
        Check(
            result.info.data_offset == 0x450,
            "data offset parsed"
        );
    }

    Check(
        !ParseRomFsHeader(nullptr, RomFsHeaderSize, 0x2000).valid,
        "null input rejected"
    );

    Check(
        !ParseRomFsHeader(data.data(), 0x4F, 0x2000).valid,
        "truncated header rejected"
    );

    Check(
        !ParseRomFsHeader(data.data(), data.size(), 0x40).valid,
        "level smaller than header rejected"
    );

    {
        auto invalid = data;
        WriteU64(invalid.data(), 0x40);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "invalid header size rejected"
        );
    }

    {
        auto invalid = data;
        WriteU64(invalid.data() + 0x10, 0xFFFFFFFFFFFFFFFFULL);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "table overflow rejected"
        );
    }

    {
        auto invalid = data;
        WriteU64(invalid.data() + 0x48, 0x2001);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "data offset beyond level rejected"
        );
    }

    {
        auto invalid = data;
        WriteU64(invalid.data() + 0x08, 0x20);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "table overlapping header rejected"
        );
    }

    {
        auto invalid = data;

        // La tabla de metadatos de directorios invade la tabla hash.
        WriteU64(invalid.data() + 0x18, 0x100);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "overlapping RomFS tables rejected"
        );
    }

    {
        auto invalid = data;

        // El área de datos comienza dentro de la tabla de metadatos.
        WriteU64(invalid.data() + 0x48, 0x400);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "data offset inside metadata table rejected"
        );
    }

    {
        auto invalid = data;

        // La última tabla termina en 0x450.
        WriteU64(invalid.data() + 0x48, 0x44F);

        Check(
            !ParseRomFsHeader(invalid.data(), invalid.size(), 0x2000).valid,
            "data offset before final table end rejected"
        );
    }

    {
        auto valid = data;

        // Una tabla vacía no ocupa espacio ni produce solapamiento.
        WriteU64(valid.data() + 0x08, 0x2000);
        WriteU64(valid.data() + 0x10, 0);

        Check(
            ParseRomFsHeader(valid.data(), valid.size(), 0x2000).valid,
            "empty table at level boundary accepted"
        );
    }

    std::cout << (failures == 0
        ? "ROMFS HEADER: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS HEADER: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
