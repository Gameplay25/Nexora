#include "nca_encrypted_key_area.h"

#include <algorithm>

namespace Nexora::Loader {

NcaEncryptedKeyAreaResult ParseNcaEncryptedKeyArea(
    const std::uint8_t* header,
    std::size_t available_size
) {
    NcaEncryptedKeyAreaResult result;

    if (header == nullptr) {
        result.error = "La cabecera NCA es nula";
        return result;
    }

    if (available_size < NcaEncryptedKeyAreaEnd) {
        result.error = "La cabecera no contiene el area cifrada de claves";
        return result;
    }

    std::copy_n(
        header + NcaEncryptedKeyAreaOffset,
        NcaEncryptedKeyAreaSize,
        result.info.bytes.begin()
    );

    result.info.all_zero = std::all_of(
        result.info.bytes.begin(),
        result.info.bytes.end(),
        [](std::uint8_t value) {
            return value == 0;
        }
    );

    result.success = true;
    return result;
}

}
