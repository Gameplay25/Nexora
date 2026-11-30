#include "loader/nca_key_area_derivation.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

using namespace Nexora::Loader;

namespace {

constexpr const char* TestFile =
    "nexora_key_area_derivation_fixture.keys";

bool WriteKeys(const std::string& contents) {
    std::ofstream file(TestFile, std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file << contents;
    return file.good();
}

bool Equal(
    const NcaAes128Key& left,
    const NcaAes128Key& right
) {
    return left == right;
}

bool Report(bool passed, const char* name) {
    std::cout << (passed ? "PASS: " : "FAIL: ")
              << name << '\n';
    return passed;
}

bool TestApplicationDerivation() {
    const std::string fixture =
        "master_key_00=000102030405060708090a0b0c0d0e0f\n"
        "aes_kek_generation_source=101112131415161718191a1b1c1d1e1f\n"
        "nca_key_area_key_application_source=202122232425262728292a2b2c2d2e2f\n"
        "aes_key_generation_source=303132333435363738393a3b3c3d3e3f\n";

    if (!WriteKeys(fixture)) {
        return Report(false, "fixture de derivacion creado");
    }

    KeyManager keys;
    if (!keys.Load(TestFile)) {
        return Report(false, "fixture de derivacion cargado");
    }

    const auto result = DeriveNcaKeyAreaKey(
        keys, 0, NcaKeyAreaCategory::Application
    );

    const NcaAes128Key expected = {
        0x55,0xbb,0x9d,0xaf,0xc9,0xf4,0xa5,0xe9,
        0x20,0x60,0x5a,0x3c,0x61,0xff,0x22,0x3e
    };

    return Report(
        result.success &&
        !result.used_prederived_key &&
        Equal(result.key, expected),
        "derivacion Application con vector fijo"
    );
}

bool TestLegacySourceAlias() {
    const std::string fixture =
        "master_key_00=000102030405060708090a0b0c0d0e0f\n"
        "aes_kek_generation_source=101112131415161718191a1b1c1d1e1f\n"
        "key_area_key_ocean_source=202122232425262728292a2b2c2d2e2f\n"
        "aes_key_generation_source=303132333435363738393a3b3c3d3e3f\n";

    if (!WriteKeys(fixture)) {
        return Report(false, "fixture legacy creado");
    }

    KeyManager keys;
    if (!keys.Load(TestFile)) {
        return Report(false, "fixture legacy cargado");
    }

    const auto result = DeriveNcaKeyAreaKey(
        keys, 0, NcaKeyAreaCategory::Ocean
    );

    const NcaAes128Key expected = {
        0x55,0xbb,0x9d,0xaf,0xc9,0xf4,0xa5,0xe9,
        0x20,0x60,0x5a,0x3c,0x61,0xff,0x22,0x3e
    };

    return Report(
        result.success && Equal(result.key, expected),
        "alias legacy de fuente Ocean"
    );
}

bool TestPrederivedKey() {
    const std::string fixture =
        "key_area_key_system_00=00112233445566778899aabbccddeeff\n";

    if (!WriteKeys(fixture)) {
        return Report(false, "fixture prederivado creado");
    }

    KeyManager keys;
    if (!keys.Load(TestFile)) {
        return Report(false, "fixture prederivado cargado");
    }

    const auto result = DeriveNcaKeyAreaKey(
        keys, 0, NcaKeyAreaCategory::System
    );

    const NcaAes128Key expected = {
        0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,
        0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff
    };

    return Report(
        result.success &&
        result.used_prederived_key &&
        Equal(result.key, expected),
        "uso directo de Key Area Key prederivada"
    );
}

bool TestMissingMasterKey() {
    if (!WriteKeys(
        "aes_kek_generation_source=101112131415161718191a1b1c1d1e1f\n"
        "nca_key_area_key_application_source=202122232425262728292a2b2c2d2e2f\n"
        "aes_key_generation_source=303132333435363738393a3b3c3d3e3f\n"
    )) {
        return Report(false, "fixture sin master creado");
    }

    KeyManager keys;
    if (!keys.Load(TestFile)) {
        return Report(false, "fixture sin master cargado");
    }

    const auto result = DeriveNcaKeyAreaKey(
        keys, 0, NcaKeyAreaCategory::Application
    );

    return Report(
        !result.success && !result.error.empty(),
        "rechazo cuando falta master_key"
    );
}

bool TestInvalidCategory() {
    KeyManager keys;

    const auto result = DeriveNcaKeyAreaKey(
        keys, 0, NcaKeyAreaCategory::Unknown
    );

    return Report(
        !result.success && !result.error.empty(),
        "rechazo de categoria desconocida"
    );
}

} // namespace

int main() {
    bool passed = true;

    passed &= TestApplicationDerivation();
    passed &= TestLegacySourceAlias();
    passed &= TestPrederivedKey();
    passed &= TestMissingMasterKey();
    passed &= TestInvalidCategory();

    std::remove(TestFile);

    std::cout << (passed
        ? "NCA KEY AREA DERIVATION: TODAS LAS PRUEBAS SUPERADAS\n"
        : "NCA KEY AREA DERIVATION: PRUEBAS FALLIDAS\n");

    return passed ? 0 : 1;
}
