#include "nca_key_area_derivation.h"

#include <cstdio>

#include <openssl/crypto.h>

namespace Nexora::Loader {
namespace {

const char* CategoryName(NcaKeyAreaCategory category) {
    switch (category) {
        case NcaKeyAreaCategory::Application:
            return "application";
        case NcaKeyAreaCategory::Ocean:
            return "ocean";
        case NcaKeyAreaCategory::System:
            return "system";
        default:
            return nullptr;
    }
}

bool Decrypt(
    const NcaAes128Key& key,
    const NcaAes128Key& input,
    NcaAes128Key& output
) {
    return Aes128EcbDecryptBlock(key, input, output);
}

} // namespace

NcaKeyAreaKeyResult DeriveNcaKeyAreaKey(
    const KeyManager& keys,
    std::uint8_t master_key_generation,
    NcaKeyAreaCategory category
) {
    NcaKeyAreaKeyResult result;

    const char* category_name = CategoryName(category);
    if (category_name == nullptr) {
        result.error = "Categoria Key Area no soportada";
        return result;
    }

    char suffix[3]{};
    std::snprintf(
        suffix,
        sizeof(suffix),
        "%02x",
        static_cast<unsigned int>(master_key_generation)
    );

    const std::string derived_name =
        std::string("key_area_key_") + category_name + "_" + suffix;

    if (const NcaAes128Key* existing = keys.GetKey(derived_name)) {
        result.key = *existing;
        result.success = true;
        result.used_prederived_key = true;
        return result;
    }

    char master_name[14]{};
    std::snprintf(
        master_name,
        sizeof(master_name),
        "master_key_%02x",
        static_cast<unsigned int>(master_key_generation)
    );

    const NcaAes128Key* master_key = keys.GetKey(master_name);
    const NcaAes128Key* kek_generation_source =
        keys.GetKey("aes_kek_generation_source");
    const NcaAes128Key* key_generation_source =
        keys.GetKey("aes_key_generation_source");

    const std::string nca_source_name =
        std::string("nca_key_area_key_") + category_name + "_source";

    const std::string legacy_source_name =
        std::string("key_area_key_") + category_name + "_source";

    const NcaAes128Key* category_source =
        keys.GetKey(nca_source_name);

    const NcaAes128Key* legacy_source =
        keys.GetKey(legacy_source_name);

    if (category_source != nullptr && legacy_source != nullptr) {
        result.error =
            "Fuentes de categoria duplicadas con nombres alternativos";
        return result;
    }

    if (category_source == nullptr) {
        category_source = legacy_source;
    }

    if (master_key == nullptr) {
        result.error = "Falta la master_key solicitada";
        return result;
    }

    if (kek_generation_source == nullptr ||
        key_generation_source == nullptr ||
        category_source == nullptr) {
        result.error = "Faltan fuentes necesarias para derivar Key Area Key";
        return result;
    }

    NcaAes128Key intermediate_kek{};
    NcaAes128Key category_kek{};
    NcaAes128Key candidate{};

    const bool first = Decrypt(
        *master_key,
        *kek_generation_source,
        intermediate_kek
    );

    const bool second = first && Decrypt(
        intermediate_kek,
        *category_source,
        category_kek
    );

    const bool third = second && Decrypt(
        category_kek,
        *key_generation_source,
        candidate
    );

    if (third) {
        result.key = candidate;
        result.success = true;
    } else {
        result.error = "Fallo durante la derivacion AES-128-ECB";
    }

    OPENSSL_cleanse(
        intermediate_kek.data(),
        intermediate_kek.size()
    );
    OPENSSL_cleanse(
        category_kek.data(),
        category_kek.size()
    );
    OPENSSL_cleanse(
        candidate.data(),
        candidate.size()
    );

    return result;
}

} // namespace Nexora::Loader
