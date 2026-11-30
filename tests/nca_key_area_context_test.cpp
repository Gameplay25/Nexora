#include "loader/nca_key_area_context.h"

#include <cstdint>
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

NcaInfo MakeNca(std::uint8_t category) {
    NcaInfo nca;
    nca.key_area_encryption_key_index = category;
    nca.key_generation_old = 2;
    nca.key_generation = 7;
    nca.signature_key_generation = 4;
    return nca;
}

NcaEncryptedKeyAreaInfo MakeArea(bool all_zero) {
    NcaEncryptedKeyAreaInfo area;
    area.all_zero = all_zero;
    return area;
}

void TestApplicationCategory() {
    const auto result = ResolveNcaKeyAreaContext(
        MakeNca(0), MakeArea(false));

    Check(
        result.success &&
        result.context.category == NcaKeyAreaCategory::Application &&
        result.context.raw_key_area_encryption_key_index == 0,
        "categoria Application"
    );
}

void TestOceanCategory() {
    const auto result = ResolveNcaKeyAreaContext(
        MakeNca(1), MakeArea(false));

    Check(
        result.success &&
        result.context.category == NcaKeyAreaCategory::Ocean,
        "categoria Ocean"
    );
}

void TestSystemCategory() {
    const auto result = ResolveNcaKeyAreaContext(
        MakeNca(2), MakeArea(false));

    Check(
        result.success &&
        result.context.category == NcaKeyAreaCategory::System,
        "categoria System"
    );
}

void TestInvalidCategories() {
    const auto three = ResolveNcaKeyAreaContext(
        MakeNca(3), MakeArea(false));

    const auto maximum = ResolveNcaKeyAreaContext(
        MakeNca(0xFF), MakeArea(false));

    Check(
        !three.success &&
        three.context.category == NcaKeyAreaCategory::Unknown &&
        !maximum.success,
        "rechazo de indices de categoria no soportados"
    );
}

void TestInternalKeyAreaPath() {
    const auto result = ResolveNcaKeyAreaContext(
        MakeNca(0), MakeArea(false));

    Check(
        result.success &&
        !result.context.has_rights_id &&
        result.context.content_key_source ==
            NcaContentKeySource::KeyArea,
        "seleccion de ruta Key Area sin Rights ID"
    );
}

void TestRightsIdPath() {
    NcaInfo nca = MakeNca(1);
    nca.rights_id[0] = 0x12;
    nca.rights_id[15] = 0x34;

    const auto result = ResolveNcaKeyAreaContext(
        nca, MakeArea(false));

    Check(
        result.success &&
        result.context.has_rights_id &&
        result.context.content_key_source ==
            NcaContentKeySource::RightsId &&
        result.context.rights_id[0] == 0x12 &&
        result.context.rights_id[15] == 0x34,
        "deteccion y conservacion de Rights ID"
    );
}

void TestGenerationPreservation() {
    NcaInfo nca = MakeNca(2);
    nca.key_generation_old = 0xFE;
    nca.key_generation = 0xFD;
    nca.signature_key_generation = 0xFC;

    const auto result = ResolveNcaKeyAreaContext(
        nca, MakeArea(false));

    Check(
        result.success &&
        result.context.key_generation_old == 0xFE &&
        result.context.key_generation == 0xFD &&
        result.context.signature_key_generation == 0xFC,
        "conservacion literal de generaciones sin derivacion"
    );
}

void TestEmptyEncryptedArea() {
    const auto result = ResolveNcaKeyAreaContext(
        MakeNca(0), MakeArea(true));

    Check(
        result.success &&
        result.context.encrypted_key_area_all_zero,
        "area cifrada vacia conservada como estado informativo"
    );
}

void TestNonEmptyEncryptedArea() {
    const auto result = ResolveNcaKeyAreaContext(
        MakeNca(0), MakeArea(false));

    Check(
        result.success &&
        !result.context.encrypted_key_area_all_zero,
        "area cifrada no vacia"
    );
}

} // namespace

int main() {
    TestApplicationCategory();
    TestOceanCategory();
    TestSystemCategory();
    TestInvalidCategories();
    TestInternalKeyAreaPath();
    TestRightsIdPath();
    TestGenerationPreservation();
    TestEmptyEncryptedArea();
    TestNonEmptyEncryptedArea();

    std::cout << "\nNCA KEY AREA CONTEXT: "
              << (failures == 0 ? "TODAS LAS PRUEBAS SUPERADAS"
                                : "HAY PRUEBAS FALLIDAS")
              << " (" << failures << " fallos)\n";

    return failures == 0 ? 0 : 1;
}
