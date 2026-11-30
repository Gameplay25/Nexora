#pragma once

#include "nca_key_area_context.h"
#include "nca_key_area_decryptor.h"
#include "nca_key_generation.h"

#include <array>
#include <cstdint>
#include <string>

namespace Nexora::Loader {

class KeyManager;

enum class NcaKeyAreaPipelineStatus : std::uint8_t {
    Failed,
    Ready,
    RequiresRightsId
};

struct NcaKeyAreaPipelineResult {
    NcaKeyAreaPipelineResult() = default;
    ~NcaKeyAreaPipelineResult();

    NcaKeyAreaPipelineResult(const NcaKeyAreaPipelineResult&) = delete;
    NcaKeyAreaPipelineResult& operator=(
        const NcaKeyAreaPipelineResult&
    ) = delete;

    NcaKeyAreaPipelineResult(
        NcaKeyAreaPipelineResult&& other
    ) noexcept;

    NcaKeyAreaPipelineResult& operator=(
        NcaKeyAreaPipelineResult&& other
    ) noexcept;

    void Clear() noexcept;

    NcaKeyAreaPipelineStatus status =
        NcaKeyAreaPipelineStatus::Failed;

    NcaKeyAreaContext context;

    std::uint8_t master_key_generation = 0;
    bool has_master_key_generation = false;

    std::array<NcaAes128Key, NcaKeyAreaBlockCount> keys{};

    std::string error;

    bool IsReady() const {
        return status == NcaKeyAreaPipelineStatus::Ready;
    }

    bool RequiresRightsId() const {
        return status == NcaKeyAreaPipelineStatus::RequiresRightsId;
    }
};

// Resolves the NCA key context and decrypts its internal Key Area.
// Rights ID NCAs are deliberately returned as RequiresRightsId:
// their title key must be resolved through a separate path.
NcaKeyAreaPipelineResult ProcessNcaKeyArea(
    const KeyManager& key_manager,
    const NcaInfo& nca,
    const NcaEncryptedKeyAreaInfo& encrypted_area
);

}
