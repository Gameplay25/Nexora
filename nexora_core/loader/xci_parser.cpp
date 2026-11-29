#include "xci_parser.h"
#include "file_reader.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <utility>

namespace Nexora::Loader {

namespace {

constexpr std::size_t XciHeaderSize = 0x200;
constexpr std::size_t Hfs0HashOffset = 0x140;
constexpr std::size_t Hfs0HashSize = 32;
constexpr std::size_t HashBlockSize = 16 * 1024;

std::uint64_t ReadU64LE(
    const std::array<std::uint8_t, XciHeaderSize>& data,
    std::size_t offset
) {
    std::uint64_t value = 0;

    for (std::size_t i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(data[offset + i])
            << (i * 8);
    }

    return value;
}

bool Matches(
    const std::uint8_t* data,
    const char* magic,
    std::size_t length
) {
    for (std::size_t i = 0; i < length; ++i) {
        if (data[i] != static_cast<std::uint8_t>(magic[i])) {
            return false;
        }
    }

    return true;
}

bool IsKnownPartition(const std::string& name) {
    return name == "update" ||
           name == "normal" ||
           name == "secure" ||
           name == "logo";
}

bool IsNcaSignature(const std::uint8_t* data) {
    return Matches(data, "NCA0", 4) ||
           Matches(data, "NCA2", 4) ||
           Matches(data, "NCA3", 4);
}

bool HasNcaExtension(const std::string& name) {
    if (name.size() < 4) {
        return false;
    }

    const std::size_t offset = name.size() - 4;

    return name[offset] == '.' &&
           (name[offset + 1] == 'n' || name[offset + 1] == 'N') &&
           (name[offset + 2] == 'c' || name[offset + 2] == 'C') &&
           (name[offset + 3] == 'a' || name[offset + 3] == 'A');
}

bool VerifyHfs0HeaderHash(
    FileReader& reader,
    std::uint64_t offset,
    std::uint64_t size,
    const std::uint8_t* expected_hash
) {
    EVP_MD_CTX* context = EVP_MD_CTX_new();

    if (context == nullptr) {
        return false;
    }

    if (EVP_DigestInit_ex(context, EVP_sha256(), nullptr) != 1) {
        EVP_MD_CTX_free(context);
        return false;
    }

    std::array<std::uint8_t, HashBlockSize> buffer{};
    std::uint64_t processed = 0;

    while (processed < size) {
        const std::uint64_t remaining = size - processed;

        const std::size_t chunk_size =
            remaining < buffer.size()
                ? static_cast<std::size_t>(remaining)
                : buffer.size();

        if (!reader.Read(
                offset + processed,
                buffer.data(),
                chunk_size
            )) {
            EVP_MD_CTX_free(context);
            return false;
        }

        if (EVP_DigestUpdate(
                context,
                buffer.data(),
                chunk_size
            ) != 1) {
            EVP_MD_CTX_free(context);
            return false;
        }

        processed += chunk_size;
    }

    std::array<std::uint8_t, EVP_MAX_MD_SIZE> digest{};
    unsigned int digest_size = 0;

    const bool digest_valid =
        EVP_DigestFinal_ex(
            context,
            digest.data(),
            &digest_size
        ) == 1 &&
        digest_size == Hfs0HashSize;

    EVP_MD_CTX_free(context);

    if (!digest_valid) {
        return false;
    }

    return CRYPTO_memcmp(
        digest.data(),
        expected_hash,
        Hfs0HashSize
    ) == 0;
}

} // namespace

XciResult ParseXci(FileReader& reader) {
    XciResult result;

    if (!reader.IsOpen()) {
        result.error = "El archivo no esta abierto";
        return result;
    }

    const std::uint64_t file_size = reader.Size();

    if (file_size < XciHeaderSize) {
        result.error = "Encabezado XCI incompleto";
        return result;
    }

    std::array<std::uint8_t, XciHeaderSize> header{};

    if (!reader.Read(0, header.data(), header.size())) {
        result.error = "No se pudo leer el encabezado XCI";
        return result;
    }

    if (!Matches(header.data() + 0x100, "HEAD", 4)) {
        result.error = "Firma XCI invalida";
        return result;
    }

    const std::uint64_t hfs0_offset =
        ReadU64LE(header, 0x130);

    const std::uint64_t hfs0_header_size =
        ReadU64LE(header, 0x138);

    if (hfs0_offset < XciHeaderSize) {
        result.error = "Offset HFS0 fuera de rango";
        return result;
    }

    if (hfs0_offset > file_size) {
        result.error = "Offset HFS0 posterior al final del archivo";
        return result;
    }

    const std::uint64_t available_size =
        file_size - hfs0_offset;

    if (hfs0_header_size < 0x10) {
        result.error = "Tamano de cabecera HFS0 demasiado pequeno";
        return result;
    }

    if (hfs0_header_size > available_size) {
        result.error = "Cabecera HFS0 excede los limites del archivo";
        return result;
    }

    if (!VerifyHfs0HeaderHash(
            reader,
            hfs0_offset,
            hfs0_header_size,
            header.data() + Hfs0HashOffset
        )) {
        result.error = "Hash SHA-256 del encabezado HFS0 invalido";
        return result;
    }

    Hfs0Result hfs0 = ParseHfs0(
        reader,
        hfs0_offset,
        available_size
    );

    if (!hfs0.valid) {
        result.error = "Particion HFS0 invalida: " + hfs0.error;
        return result;
    }

    if (hfs0.data_offset != hfs0_header_size) {
        result.error = "El tamano declarado de la cabecera HFS0 no coincide";
        return result;
    }

    try {
        result.partitions.reserve(hfs0.entries.size());

        const std::uint64_t payload_absolute =
            hfs0_offset + hfs0.data_offset;

        for (const Hfs0Entry& entry : hfs0.entries) {
            if (!IsKnownPartition(entry.name)) {
                continue;
            }

            if (hfs0.data_offset > available_size ||
                entry.offset > available_size - hfs0.data_offset ||
                entry.size > available_size - hfs0.data_offset - entry.offset) {
                result.error = "Particion XCI fuera de los limites";
                return result;
            }

            const std::uint64_t partition_offset =
                payload_absolute + entry.offset;

            Hfs0Result nested_hfs0 = ParseHfs0(
                reader,
                partition_offset,
                entry.size
            );

            if (!nested_hfs0.valid) {
                result.error =
                    "Particion anidada invalida (" +
                    entry.name + "): " + nested_hfs0.error;
                return result;
            }

            XciPartition partition;
            partition.name = entry.name;
            partition.offset = partition_offset;
            partition.size = entry.size;
            partition.hfs0 = std::move(nested_hfs0);

            constexpr std::uint64_t NcaSignatureOffset = 0x200;
            constexpr std::uint64_t NcaMinimumSize = 0x204;

            for (const Hfs0Entry& file_entry : partition.hfs0.entries) {
                const bool named_nca = HasNcaExtension(file_entry.name);
                bool signature_nca = false;

                if (!named_nca && file_entry.size >= NcaMinimumSize) {
                    const std::uint64_t nca_offset =
                        partition_offset +
                        partition.hfs0.data_offset +
                        file_entry.offset;

                    std::array<std::uint8_t, 4> signature{};

                    if (!reader.Read(
                            nca_offset + NcaSignatureOffset,
                            signature.data(),
                            signature.size()
                        )) {
                        result.error =
                            "No se pudo leer la firma de un archivo interno";
                        return result;
                    }

                    signature_nca = IsNcaSignature(signature.data());
                }

                if (!named_nca && !signature_nca) {
                    continue;
                }

                XciNcaFile nca;
                nca.name = file_entry.name;
                nca.offset =
                    partition_offset +
                    partition.hfs0.data_offset +
                    file_entry.offset;
                nca.size = file_entry.size;

                partition.nca_files.push_back(std::move(nca));
            }

            result.partitions.push_back(std::move(partition));
        }
    } catch (const std::bad_alloc&) {
        result.error = "Memoria insuficiente al explorar particiones XCI";
        return result;
    } catch (const std::length_error&) {
        result.error = "Estructura de particiones XCI demasiado grande";
        return result;
    }

    result.valid = true;
    result.hfs0_offset = hfs0_offset;
    result.hfs0_header_size = hfs0_header_size;
    result.hfs0_region_size = available_size;
    result.hfs0 = std::move(hfs0);

    return result;
}

} // namespace Nexora::Loader
