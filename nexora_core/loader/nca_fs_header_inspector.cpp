#include "nca_fs_header_inspector.h"

#include <array>
#include <cstdint>
#include <new>
#include <stdexcept>

#include <openssl/crypto.h>
#include <openssl/evp.h>

namespace Nexora::Loader {
namespace {

constexpr std::size_t NcaFsHeaderHashTableOffset = 0x280;
constexpr std::size_t NcaFsHeaderDataOffset = 0x400;
constexpr std::size_t NcaFsHeaderHashSize = 0x20;
constexpr std::size_t NcaFsHeaderCount = 4;

bool VerifyFsHeaderHash(
    const std::uint8_t* header,
    const std::uint8_t* expected_hash
) {
    std::array<std::uint8_t, NcaFsHeaderHashSize> calculated_hash{};
    unsigned int calculated_size = 0;

    if (EVP_Digest(
            header,
            NcaFsHeaderSize,
            calculated_hash.data(),
            &calculated_size,
            EVP_sha256(),
            nullptr) != 1) {
        return false;
    }

    if (calculated_size != NcaFsHeaderHashSize) {
        return false;
    }

    return CRYPTO_memcmp(
        calculated_hash.data(),
        expected_hash,
        NcaFsHeaderHashSize) == 0;
}

} // namespace

NcaFsHeaderInspectionResult InspectNcaFsHeaders(
    const NcaHeaderBuffer& decrypted_header,
    const NcaInfo& nca_info
) {
    NcaFsHeaderInspectionResult result;

    try {
        for (std::size_t i = 0;
             i < NcaFsHeaderCount && i < nca_info.sections.size();
             ++i) {

            if (!nca_info.sections[i].present) {
                continue;
            }

            const std::size_t header_offset =
                NcaFsHeaderDataOffset + i * NcaFsHeaderSize;

            const std::size_t hash_offset =
                NcaFsHeaderHashTableOffset + i * NcaFsHeaderHashSize;

            NcaFsHeaderEntryInspection entry;
            entry.section_index = i;

            entry.hash_valid = VerifyFsHeaderHash(
                decrypted_header.data() + header_offset,
                decrypted_header.data() + hash_offset
            );

            // Se analiza incluso cuando el hash no coincide:
            // así conservamos información útil para diagnosticar
            // corrupción o inconsistencias en el contenido.
            entry.header = ParseNcaFsHeader(
                decrypted_header.data() + header_offset,
                NcaFsHeaderSize
            );

            result.entries.push_back(std::move(entry));
        }

        result.success = true;
    } catch (const std::bad_alloc&) {
        result.error = "Memoria insuficiente al inspeccionar FS Headers";
    } catch (const std::length_error&) {
        result.error = "Limite de almacenamiento excedido";
    }

    return result;
}

}
