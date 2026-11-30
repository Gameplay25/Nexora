#include "nca_key_generation.h"

#include <algorithm>

namespace Nexora::Loader {

bool ResolveNcaMasterKeyGeneration(
    std::uint8_t key_generation_old,
    std::uint8_t key_generation,
    NcaMasterKeyGenerationResult& result
) {
    result = {};

    const std::uint8_t raw_generation =
        std::max(key_generation_old, key_generation);

    result.raw_crypto_generation = raw_generation;

    // hactool's keyset contains 0x20 master-key slots.
    // Raw generation 0x20 maps to slot 0x1F.
    if (raw_generation > NcaMaximumCryptoGeneration) {
        result.error =
            "Generacion criptografica NCA fuera del rango soportado";
        return false;
    }

    result.master_key_generation =
        raw_generation == 0
            ? 0
            : static_cast<std::uint8_t>(raw_generation - 1);

    if (result.master_key_generation >=
        NcaMasterKeyGenerationCount) {
        result.error = "Indice master_key fuera del rango disponible";
        result.master_key_generation = 0;
        return false;
    }

    result.success = true;
    return true;
}

}
