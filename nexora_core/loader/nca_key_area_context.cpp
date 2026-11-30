#include "nca_key_area_context.h"

#include <algorithm>

namespace Nexora::Loader {
namespace {

bool HasRightsId(
    const std::array<std::uint8_t, 16>& rights_id
) {
    return std::any_of(
        rights_id.begin(),
        rights_id.end(),
        [](std::uint8_t value) {
            return value != 0;
        }
    );
}

bool DecodeCategory(
    std::uint8_t raw,
    NcaKeyAreaCategory& category
) {
    switch (raw) {
        case 0:
            category = NcaKeyAreaCategory::Application;
            return true;

        case 1:
            category = NcaKeyAreaCategory::Ocean;
            return true;

        case 2:
            category = NcaKeyAreaCategory::System;
            return true;

        default:
            category = NcaKeyAreaCategory::Unknown;
            return false;
    }
}

} // namespace

NcaKeyAreaContextResult ResolveNcaKeyAreaContext(
    const NcaInfo& nca,
    const NcaEncryptedKeyAreaInfo& encrypted_key_area
) {
    NcaKeyAreaContextResult result;

    NcaKeyAreaCategory category =
        NcaKeyAreaCategory::Unknown;

    if (!DecodeCategory(
            nca.key_area_encryption_key_index,
            category)) {
        result.error =
            "Indice de categoria de clave NCA no soportado";
        return result;
    }

    NcaKeyAreaContext context;

    context.category = category;
    context.raw_key_area_encryption_key_index =
        nca.key_area_encryption_key_index;

    // Preserve raw generation values. Their interpretation depends
    // on Nintendo's version-dependent key-generation rules.
    context.key_generation_old = nca.key_generation_old;
    context.key_generation = nca.key_generation;
    context.signature_key_generation =
        nca.signature_key_generation;

    context.rights_id = nca.rights_id;
    context.has_rights_id = HasRightsId(nca.rights_id);

    context.content_key_source = context.has_rights_id
        ? NcaContentKeySource::RightsId
        : NcaContentKeySource::KeyArea;

    context.encrypted_key_area_all_zero =
        encrypted_key_area.all_zero;

    result.context = context;
    result.success = true;
    return result;
}

}
