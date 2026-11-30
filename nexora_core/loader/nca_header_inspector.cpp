#include "nca_header_inspector.h"

#include <algorithm>
#include <cstdint>

namespace Nexora::Loader {

NcaHeaderInspection InspectNcaHeader(
    FileReader& reader,
    std::uint64_t offset,
    std::uint64_t size,
    const NcaHeaderKey& key
) {
    NcaHeaderInspection result;

    if (!reader.IsOpen()) {
        result.error = "El archivo no esta abierto";
        return result;
    }

    if (offset > reader.Size() ||
        size > reader.Size() - offset) {
        result.error = "El rango NCA esta fuera del archivo";
        return result;
    }

    if (size < NcaEncryptedHeaderSize) {
        result.error = "El NCA no contiene una cabecera completa";
        return result;
    }

    NcaHeaderBuffer header{};

    if (!reader.Read(offset, header.data(), header.size())) {
        result.error = "No se pudo leer la cabecera NCA";
        return result;
    }

    const NcaHeaderCryptoResult crypto =
        DecryptNcaHeader(header, key);

    if (!crypto.success) {
        result.error = "No se pudo descifrar la cabecera NCA";
        return result;
    }

    result.version = crypto.version;

    NcaMetadataBuffer metadata{};

    std::copy_n(
        header.begin(),
        metadata.size(),
        metadata.begin()
    );

    result.nca = ParseNcaHeader(metadata, size);

    if (!result.nca.valid) {
        result.error = result.nca.error;
        return result;
    }

    // Extrae el area cifrada de claves sin intentar descifrarla.
    result.encrypted_key_area = ParseNcaEncryptedKeyArea(
        header.data(),
        header.size()
    );

    if (!result.encrypted_key_area.success) {
        result.error = result.encrypted_key_area.error;
        return result;
    }

    // La cabecera completa ya esta descifrada.
    // Reutilizamos el mismo buffer para inspeccionar los FS Headers.
    result.fs_headers = InspectNcaFsHeaders(
        header,
        result.nca.info
    );

    // success conserva su significado original:
    // los metadatos principales del NCA son validos.
    // fs_headers.success informa por separado si termino su recorrido.
    result.success = true;
    return result;
}

}
