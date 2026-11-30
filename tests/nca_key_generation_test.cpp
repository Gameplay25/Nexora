#include "loader/nca_key_generation.h"

#include <iostream>

using namespace Nexora::Loader;

namespace {

int failures = 0;

void Check(bool condition, const char* name) {
    if (condition) {
        std::cout << "PASS: " << name << '\n';
    } else {
        std::cout << "FAIL: " << name << '\n';
        ++failures;
    }
}

void TestGenerationZero() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(0, 0, result);

    Check(
        ok && result.master_key_generation == 0,
        "generacion 0 selecciona master_key_00"
    );
}

void TestGenerationOne() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(1, 0, result);

    Check(
        ok && result.master_key_generation == 0,
        "generacion 1 selecciona master_key_00"
    );
}

void TestNewFieldGenerationOne() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(0, 1, result);

    Check(
        ok && result.master_key_generation == 0,
        "campo nuevo con generacion 1 selecciona master_key_00"
    );
}

void TestOldFieldWins() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(7, 2, result);

    Check(
        ok &&
        result.raw_crypto_generation == 7 &&
        result.master_key_generation == 6,
        "se utiliza el mayor valor del campo antiguo"
    );
}

void TestNewFieldWins() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(2, 7, result);

    Check(
        ok &&
        result.raw_crypto_generation == 7 &&
        result.master_key_generation == 6,
        "se utiliza el mayor valor del campo nuevo"
    );
}

void TestGenerationTwo() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(2, 1, result);

    Check(
        ok && result.master_key_generation == 1,
        "generacion 2 selecciona master_key_01"
    );
}

void TestMaximumGeneration() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(
        NcaMaximumCryptoGeneration,
        0x1F,
        result
    );

    Check(
        ok &&
        result.raw_crypto_generation == 0x20 &&
        result.master_key_generation == 0x1F,
        "generacion maxima selecciona master_key_1f"
    );
}

void TestRejectGenerationAboveMaximum() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(0x21, 0, result);

    Check(
        !ok &&
        !result.success &&
        !result.error.empty(),
        "rechaza generacion superior al maximo"
    );
}

void TestRejectInvalidGeneration() {
    NcaMasterKeyGenerationResult result;

    const bool ok = ResolveNcaMasterKeyGeneration(0xFF, 0, result);

    Check(
        !ok &&
        !result.success &&
        !result.error.empty(),
        "rechaza generacion 0xff"
    );
}

void TestOutputResetOnFailure() {
    NcaMasterKeyGenerationResult result;
    result.success = true;
    result.master_key_generation = 0x1F;

    const bool ok = ResolveNcaMasterKeyGeneration(0xFF, 0, result);

    Check(
        !ok &&
        !result.success &&
        result.master_key_generation == 0,
        "limpia el resultado anterior cuando falla"
    );
}

}

int main() {
    TestGenerationZero();
    TestGenerationOne();
    TestNewFieldGenerationOne();
    TestOldFieldWins();
    TestNewFieldWins();
    TestGenerationTwo();
    TestMaximumGeneration();
    TestRejectGenerationAboveMaximum();
    TestRejectInvalidGeneration();
    TestOutputResetOnFailure();

    std::cout << "\nNCA KEY GENERATION: "
              << (failures == 0
                    ? "TODAS LAS PRUEBAS SUPERADAS"
                    : "HAY PRUEBAS FALLIDAS")
              << " (" << failures << " fallos)\n";

    return failures == 0 ? 0 : 1;
}
