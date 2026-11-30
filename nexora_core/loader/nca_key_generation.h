#pragma once

#include <cstdint>
#include <string>

namespace Nexora::Loader {

constexpr std::uint8_t NcaMasterKeyGenerationCount = 0x20;
constexpr std::uint8_t NcaMaximumCryptoGeneration = 0x20;

struct NcaMasterKeyGenerationResult {
    bool success = false;
    std::uint8_t raw_crypto_generation = 0;
    std::uint8_t master_key_generation = 0;
    std::string error;
};

// NCA crypto generation is max(old, new).
// Raw generations 0 and 1 both select master_key_00.
// Raw generation N >= 2 selects master_key_(N - 1).
bool ResolveNcaMasterKeyGeneration(
    std::uint8_t key_generation_old,
    std::uint8_t key_generation,
    NcaMasterKeyGenerationResult& result
);

}
