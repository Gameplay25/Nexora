#include "nca_key_area_pipeline.h"

#include "key_manager.h"
#include "nca_key_area_derivation.h"

#include <openssl/crypto.h>

#include <utility>

namespace Nexora::Loader {

NcaKeyAreaPipelineResult::~NcaKeyAreaPipelineResult() {
    Clear();
}

NcaKeyAreaPipelineResult::NcaKeyAreaPipelineResult(
    NcaKeyAreaPipelineResult&& other
) noexcept {
    *this = std::move(other);
}

NcaKeyAreaPipelineResult& NcaKeyAreaPipelineResult::operator=(
    NcaKeyAreaPipelineResult&& other
) noexcept {
    if (this == &other) {
        return *this;
    }

    Clear();

    status = other.status;
    context = std::move(other.context);
    master_key_generation = other.master_key_generation;
    has_master_key_generation = other.has_master_key_generation;
    keys = other.keys;
    error = std::move(other.error);

    other.Clear();
    return *this;
}

void NcaKeyAreaPipelineResult::Clear() noexcept {
    OPENSSL_cleanse(keys.data(), sizeof(keys));

    status = NcaKeyAreaPipelineStatus::Failed;
    context = {};
    master_key_generation = 0;
    has_master_key_generation = false;
    error.clear();
}

NcaKeyAreaPipelineResult ProcessNcaKeyArea(
    const KeyManager& key_manager,
    const NcaInfo& nca,
    const NcaEncryptedKeyAreaInfo& encrypted_area
) {
    NcaKeyAreaPipelineResult result;

    const NcaKeyAreaContextResult context_result =
        ResolveNcaKeyAreaContext(nca, encrypted_area);

    if (!context_result.success) {
        result.error = context_result.error;
        return result;
    }

    result.context = context_result.context;

    // Rights ID content keys are not stored in the NCA Key Area.
    // Never attempt internal Key Area decryption for this route.
    if (result.context.content_key_source ==
        NcaContentKeySource::RightsId) {
        result.status =
            NcaKeyAreaPipelineStatus::RequiresRightsId;
        return result;
    }

    NcaMasterKeyGenerationResult generation;

    if (!ResolveNcaMasterKeyGeneration(
            result.context.key_generation_old,
            result.context.key_generation,
            generation)) {
        result.error = generation.error;
        return result;
    }

    result.master_key_generation =
        generation.master_key_generation;
    result.has_master_key_generation = true;

    NcaKeyAreaKeyResult key_area_key =
        DeriveNcaKeyAreaKey(
            key_manager,
            generation.master_key_generation,
            result.context.category
        );

    if (!key_area_key.success) {
        result.error = key_area_key.error;

        OPENSSL_cleanse(
            key_area_key.key.data(),
            key_area_key.key.size()
        );

        return result;
    }

    NcaKeyAreaDecryptionResult decrypted =
        DecryptNcaKeyArea(encrypted_area, key_area_key.key);

    // The derived Key Area Key is temporary. Do not retain it
    // in the pipeline result.
    OPENSSL_cleanse(
        key_area_key.key.data(),
        key_area_key.key.size()
    );

    if (!decrypted.success) {
        result.error = decrypted.error;

        OPENSSL_cleanse(
            decrypted.keys.data(),
            sizeof(decrypted.keys)
        );

        return result;
    }

    result.keys = decrypted.keys;

    // The decryptor result is another temporary copy.
    OPENSSL_cleanse(
        decrypted.keys.data(),
        sizeof(decrypted.keys)
    );

    result.status = NcaKeyAreaPipelineStatus::Ready;
    return result;
}

}
