#include "loader/file_reader.h"
#include "loader/nca_fs_header.h"
#include "loader/nca_integrity_meta.h"
#include "loader/nca_section_reader.h"
#include "loader/romfs_inspector.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace Nexora::Loader;

namespace {

int failures = 0;

const char* FixturePath = "nexora_romfs_inspector_fixture.bin";

constexpr std::uint64_t SectionSize = 0x8000;
constexpr std::uint64_t FinalLevelOffset = 0x6000;
constexpr std::uint64_t LevelSize = 0x2000;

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

std::array<std::uint8_t, RomFsHeaderSize> MakeRomFsHeader() {
    std::array<std::uint8_t, RomFsHeaderSize> data{};

    WriteU64(data.data() + 0x00, 0x50);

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

NcaIntegrityMetaInfoResult MakeIntegrityMeta() {
    NcaIntegrityMetaInfoResult meta;

    meta.valid = true;
    meta.version = 0x00020000;
    meta.master_hash_size = 0x20;
    meta.max_layers = 4;

    for (std::size_t i = 0; i < meta.max_layers; ++i) {
        meta.levels[i].logical_offset = i * 0x2000;
        meta.levels[i].hash_data_size = LevelSize;
        meta.levels[i].block_size_log2 = 12;
    }

    meta.master_hash[0] = 0x5A;

    return meta;
}

NcaFsHeaderResult MakeRomFsHeaderInfo() {
    NcaFsHeaderResult header;

    header.valid = true;
    header.info.supported = true;
    header.info.fs_type = NcaFsType::RomFs;
    header.info.hash_type = NcaFsHashType::HierarchicalIntegrity;
    header.info.encryption_type = NcaFsEncryptionType::None;

    return header;
}

bool WriteFixture(
    const std::array<std::uint8_t, RomFsHeaderSize>& header,
    bool place_at_final_level = true
) {
    std::vector<std::uint8_t> data(SectionSize, 0);

    const std::size_t offset = place_at_final_level
        ? static_cast<std::size_t>(FinalLevelOffset)
        : 0;

    for (std::size_t i = 0; i < header.size(); ++i) {
        data[offset + i] = header[i];
    }

    std::ofstream file(FixturePath, std::ios::binary | std::ios::trunc);

    if (!file.is_open()) {
        return false;
    }

    file.write(
        reinterpret_cast<const char*>(data.data()),
        static_cast<std::streamsize>(data.size())
    );

    return file.good();
}

bool OpenSection(
    FileReader& file,
    NcaSectionReader& section_reader
) {
    if (!file.Open(FixturePath)) {
        return false;
    }

    NcaSection section;
    section.offset = 0;
    section.size = SectionSize;
    section.present = true;

    return section_reader.Open(
        file,
        0,
        SectionSize,
        section
    );
}

bool InspectFixture(
    const NcaFsHeaderResult& fs_header,
    const NcaIntegrityMetaInfoResult& meta,
    RomFsInspectionResult& result
) {
    FileReader file;
    NcaSectionReader section_reader;

    if (!OpenSection(file, section_reader)) {
        return false;
    }

    result = InspectRomFs(section_reader, fs_header, meta);

    section_reader.Close();
    file.Close();

    return true;
}

}

int main() {
    auto valid_header = MakeRomFsHeader();
    auto valid_fs_header = MakeRomFsHeaderInfo();
    auto valid_meta = MakeIntegrityMeta();

    Check(
        WriteFixture(valid_header),
        "valid RomFS fixture created"
    );

    {
        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, valid_meta, result),
            "RomFS fixture opened"
        );

        Check(result.success, "RomFS inspected from final IVFC level");
        Check(result.header.valid, "RomFS header accepted");
        Check(
            result.header_section_offset == FinalLevelOffset,
            "RomFS header offset matches final IVFC level"
        );
        Check(
            result.data_level_index == 3,
            "final IVFC level index preserved"
        );
        Check(
            result.header.info.dir_hash_table_offset == 0x50,
            "directory hash table offset parsed"
        );
        Check(
            result.header.info.file_meta_table_size == 0x100,
            "file metadata table size parsed"
        );
        Check(
            result.header.info.data_offset == 0x450,
            "RomFS data offset parsed"
        );
        Check(
            result.integrity_meta.master_hash[0] == 0x5A,
            "IntegrityMetaInfo master hash preserved"
        );
    }

    {
        auto invalid_fs = valid_fs_header;
        invalid_fs.valid = false;

        RomFsInspectionResult result;

        Check(
            InspectFixture(invalid_fs, valid_meta, result),
            "invalid FS Header fixture opened"
        );
        Check(!result.success, "invalid FS Header rejected");
    }

    {
        auto wrong_type = valid_fs_header;
        wrong_type.info.fs_type = NcaFsType::PartitionFs;

        RomFsInspectionResult result;

        Check(
            InspectFixture(wrong_type, valid_meta, result),
            "wrong filesystem type fixture opened"
        );
        Check(!result.success, "PartitionFS rejected");
    }

    {
        auto wrong_hash = valid_fs_header;
        wrong_hash.info.hash_type = NcaFsHashType::HierarchicalSha256;

        RomFsInspectionResult result;

        Check(
            InspectFixture(wrong_hash, valid_meta, result),
            "wrong hash type fixture opened"
        );
        Check(!result.success, "non-integrity hash type rejected");
    }

    {
        auto encrypted = valid_fs_header;
        encrypted.info.encryption_type = NcaFsEncryptionType::AesCtr;

        RomFsInspectionResult result;

        Check(
            InspectFixture(encrypted, valid_meta, result),
            "encrypted section fixture opened"
        );
        Check(!result.success, "encrypted RomFS rejected");
    }

    {
        auto invalid_meta = valid_meta;
        invalid_meta.valid = false;

        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, invalid_meta, result),
            "invalid metadata fixture opened"
        );
        Check(!result.success, "invalid IntegrityMetaInfo rejected");
    }

    {
        auto out_of_bounds = valid_meta;
        out_of_bounds.levels[3].logical_offset = SectionSize - 0x10;

        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, out_of_bounds, result),
            "out-of-bounds level fixture opened"
        );
        Check(!result.success, "IVFC level outside section rejected");
    }

    {
        auto too_few_layers = valid_meta;
        too_few_layers.max_layers = 0;

        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, too_few_layers, result),
            "zero-layer metadata fixture opened"
        );
        Check(!result.success, "zero IVFC layers rejected");
    }

    {
        auto invalid_header = valid_header;
        WriteU64(invalid_header.data(), 0x40);

        Check(
            WriteFixture(invalid_header),
            "invalid RomFS header fixture created"
        );

        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, valid_meta, result),
            "invalid RomFS header fixture opened"
        );
        Check(!result.success, "invalid RomFS header size rejected");
    }

    {
        auto invalid_header = valid_header;
        WriteU64(invalid_header.data() + 0x10, 0xFFFFFFFFFFFFFFFFULL);

        Check(
            WriteFixture(invalid_header),
            "invalid table range fixture created"
        );

        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, valid_meta, result),
            "invalid table range fixture opened"
        );
        Check(!result.success, "table outside data level rejected");
    }

    {
        auto invalid_header = valid_header;
        WriteU64(invalid_header.data() + 0x48, LevelSize + 1);

        Check(
            WriteFixture(invalid_header),
            "invalid data offset fixture created"
        );

        RomFsInspectionResult result;

        Check(
            InspectFixture(valid_fs_header, valid_meta, result),
            "invalid data offset fixture opened"
        );
        Check(!result.success, "data offset outside level rejected");
    }

    std::remove(FixturePath);

    std::cout << (failures == 0
        ? "ROMFS INSPECTOR: TODAS LAS PRUEBAS SUPERADAS\n"
        : "ROMFS INSPECTOR: PRUEBAS FALLIDAS\n");

    return failures == 0 ? 0 : 1;
}
