#include "loader/nca_parser.h"
#include "loader/file_reader.h"

#include <array>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using Nexora::Loader::FileReader;
using Nexora::Loader::ParseNca;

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

static std::vector<std::uint8_t> MakeNca(
    const std::string& magic, std::size_t fileSize = 0xC00
) {
    const std::size_t HeaderSize = fileSize;

    std::vector<std::uint8_t> data(HeaderSize, 0);

    for (std::size_t i = 0; i < 4 && i < magic.size(); ++i) {
        data[0x200 + i] =
            static_cast<std::uint8_t>(magic[i]);
    }

    data[0x204] = 0;
    data[0x205] = 1;
    data[0x206] = 2;
    data[0x207] = 3;

    Put64(data, 0x208, HeaderSize);
    Put64(data, 0x210, 0x0100000000010000ULL);
    Put32(data, 0x218, 0x12345678);
    Put32(data, 0x21C, 0x87654321);

    data[0x220] = 4;
    data[0x221] = 5;

    for (std::size_t i = 0; i < 16; ++i) {
        data[0x230 + i] =
            static_cast<std::uint8_t>(i + 1);
    }

    return data;
}

static bool RunCase(
    const std::string& name,
    const std::vector<std::uint8_t>& data,
    bool expectedValid,
    std::uint64_t offset = 0,
    std::uint64_t size = UINT64_MAX
) {
    const char* path = "nexora_nca_parser_test.bin";

    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;

        if (!data.empty()) {
            file.write(
                reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size())
            );
        }

        if (!file) {
            std::remove(path);
            return false;
        }
    }

    FileReader reader;

    if (!reader.Open(path)) {
        std::remove(path);
        return false;
    }

    const auto result = ParseNca(reader, offset, size == UINT64_MAX ? data.size() : size);
    bool passed = result.valid == expectedValid;

    reader.Close();
    std::remove(path);

    std::cout << name << ": "
              << (passed ? "OK" : "FALLO");



    if (!passed) {
        std::cout << " (" << result.error << ")";
    }

    std::cout << '\n';
    return passed;
}

static bool RunMetadataTest() {
    auto data = MakeNca("NCA3");
    const char* path = "nexora_nca_parser_test.bin";

    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;
        file.write(
            reinterpret_cast<const char*>(data.data()),
            static_cast<std::streamsize>(data.size())
        );
        if (!file) return false;
    }

    FileReader reader;
    if (!reader.Open(path)) {
        std::remove(path);
        return false;
    }

    const auto result = ParseNca(reader, 0, data.size());
    bool passed = result.valid;

    if (passed) {
        passed =
            result.info.magic == "NCA3" &&
            result.info.distribution_type == 0 &&
            result.info.content_type == 1 &&
            result.info.key_generation_old == 2 &&
            result.info.key_area_encryption_key_index == 3 &&
            result.info.declared_size == 0xC00 &&
            result.info.title_id == 0x0100000000010000ULL &&
            result.info.content_index == 0x12345678 &&
            result.info.sdk_addon_version == 0x87654321 &&
            result.info.key_generation == 4 &&
            result.info.signature_key_generation == 5;
    }

    for (std::size_t i = 0; passed && i < 16; ++i) {
        passed = result.info.rights_id[i] == i + 1;
    }

    reader.Close();
    std::remove(path);

    std::cout << (passed ? "OK" : "FALLO") << std::endl;
    return passed;
}

static bool RunSectionMetadataTest() {
    auto data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 6);
    Put32(data, 0x244, 8);
    const char* path = "nexora_nca_parser_test.bin";
    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;
        file.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!file) { std::remove(path); return false; }
    }
    FileReader reader;
    if (!reader.Open(path)) { std::remove(path); return false; }
    const auto result = ParseNca(reader, 0, data.size());
    bool passed = result.valid;
    if (passed) {
        const auto& section = result.info.sections[0];
        passed = section.present &&
            section.media_start_offset == 6 &&
            section.media_end_offset == 8 &&
            section.offset == 0xC00 &&
            section.size == 0x400;
    }
    for (std::size_t i = 1; passed && i < result.info.sections.size(); ++i) {
        passed = !result.info.sections[i].present;
    }
    reader.Close();
    std::remove(path);
    std::cout << "NCA: metadata de seccion: " << (passed ? "OK" : "FALLO") << std::endl;
    return passed;
}

static bool RunInvalidSignatureTest() {
    auto data = MakeNca("NCA3");
    data[0x203] = 'X';
    return RunCase(
        "NCA: rechazo de firma incorrecta",
        data,
        false
    );
}

static bool RunInvalidFieldTest(
    const std::string& name,
    std::size_t offset,
    std::uint8_t value
) {
    auto data = MakeNca("NCA3");
    data[offset] = value;
    return RunCase(name, data, false);
}

static bool RunDeclaredSizeTest(
    const std::string& name,
    std::uint64_t declaredSize,
    bool expectedValid
) {
    auto data = MakeNca("NCA3");
    Put64(data, 0x208, declaredSize);
    return RunCase(name, data, expectedValid);
}

static bool RunTruncatedTest() {
    auto data = MakeNca("NCA3");
    data.resize(0xBFF);
    return RunCase(
        "NCA: rechazo de archivo truncado", data, false
    );
}

static bool RunSectionValidationTests() {
    bool passed = true;

    auto data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 6);
    Put32(data, 0x244, 8);
    passed &= RunCase("NCA: acepta seccion valida", data, true);

    data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x244, 8);
    passed &= RunCase("NCA: rechaza inicio cero", data, false);

    data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 6);
    passed &= RunCase("NCA: rechaza final cero", data, false);

    data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 8);
    Put32(data, 0x244, 6);
    passed &= RunCase("NCA: rechaza rango invertido", data, false);

    data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 5);
    Put32(data, 0x244, 8);
    passed &= RunCase("NCA: rechaza seccion dentro de cabecera", data, false);

    data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 6);
    Put32(data, 0x244, 17);
    passed &= RunCase("NCA: rechaza seccion fuera del NCA", data, false);

    data = MakeNca("NCA3", 0x2000);
    Put32(data, 0x240, 6);
    Put32(data, 0x244, 10);
    Put32(data, 0x250, 9);
    Put32(data, 0x254, 12);
    passed &= RunCase("NCA: rechaza secciones solapadas", data, false);

    return passed;
}

int main() {
    bool passed = true;

    passed &= RunCase(
        "NCA: firma NCA0",
        MakeNca("NCA0"),
        true
    );

    passed &= RunCase(
        "NCA: firma NCA2",
        MakeNca("NCA2"),
        true
    );

    passed &= RunCase(
        "NCA: firma NCA3",
        MakeNca("NCA3"),
        true
    );

    passed &= RunMetadataTest();
    passed &= RunSectionMetadataTest();
    passed &= RunInvalidSignatureTest();
    passed &= RunInvalidFieldTest(
        "NCA: rechazo de distribucion invalida", 0x204, 2
    );
    passed &= RunInvalidFieldTest(
        "NCA: rechazo de contenido invalido", 0x205, 6
    );

    passed &= RunDeclaredSizeTest(
        "NCA: rechazo de tamano menor que cabecera", 0xBFF, false
    );
    passed &= RunDeclaredSizeTest(
        "NCA: rechazo de tamano superior al archivo", 0xC01, false
    );
    passed &= RunDeclaredSizeTest(
        "NCA: acepta tamano exacto", 0xC00, true
    );

    passed &= RunTruncatedTest();

    passed &= RunCase(
        "NCA: rechazo de offset fuera del archivo",
        MakeNca("NCA3"), false, 0xC00, 0xC00
    );
    passed &= RunCase(
        "NCA: rechazo de rango fuera del archivo",
        MakeNca("NCA3"), false, 1, 0xC00
    );
    passed &= RunCase(
        "NCA: rechazo de offset extremo",
        MakeNca("NCA3"), false, UINT64_MAX - 0x100, 0xC00
    );
    passed &= RunSectionValidationTests();

    if (!passed) {
        std::cerr << "NEXORA NCA PARSER TEST: FALLO\n";
        return 1;
    }

    std::cout << "NEXORA NCA PARSER TEST: pruebas superadas\n";
    return 0;
}
