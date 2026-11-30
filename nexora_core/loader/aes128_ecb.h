#pragma once

#include "key_manager.h"

#include <array>
#include <cstdint>

namespace Nexora::Loader {

using Aes128EcbBlock = std::array<std::uint8_t, 16>;

// Procesa exactamente un bloque AES de 128 bits.
// No utiliza padding y conserva output si la operación falla.
bool Aes128EcbEncryptBlock(
    const NcaAes128Key& key,
    const Aes128EcbBlock& input,
    Aes128EcbBlock& output
);

bool Aes128EcbDecryptBlock(
    const NcaAes128Key& key,
    const Aes128EcbBlock& input,
    Aes128EcbBlock& output
);

}
