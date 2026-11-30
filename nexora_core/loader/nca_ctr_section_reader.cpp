#include "nca_ctr_section_reader.h"

#include <openssl/crypto.h>

#include <algorithm>
#include <array>

namespace Nexora::Loader {

bool BuildNcaCtrCounter(
    const std::array<std::uint8_t, 8>& section_ctr,
    std::uint64_t section_offset_in_nca,
    std::array<std::uint8_t, AesCtrCounterSize>& counter
) {
    counter.fill(0);

    // NCA almacena section_ctr en el orden inverso al del
    // bloque de contador AES usado por hactool.
    for (std::size_t i = 0; i < section_ctr.size(); ++i)
        counter[i] = section_ctr[section_ctr.size() - 1 - i];

    std::uint64_t block = section_offset_in_nca / 16;

    for (std::size_t i = 0; i < 8; ++i) {
        counter[15 - i] = static_cast<std::uint8_t>(block & 0xFF);
        block >>= 8;
    }

    return block == 0;
}

NcaCtrSectionReader::~NcaCtrSectionReader() {
    Close();
}

bool NcaCtrSectionReader::Open(
    NcaSectionReader& section,
    std::uint64_t section_offset_in_nca,
    const std::array<std::uint8_t, 8>& section_ctr,
    const std::array<std::uint8_t, AesCtrKeySize>& key
) {
    Close();

    if (!section.IsOpen() ||
        section.Size() == 0 ||
        section_offset_in_nca % 16 != 0) {
        return false;
    }

    std::array<std::uint8_t, AesCtrCounterSize> counter{};

    if (!BuildNcaCtrCounter(section_ctr, section_offset_in_nca, counter)) {
        OPENSSL_cleanse(counter.data(), counter.size());
        return false;
    }

    const bool opened = reader_.Open(
        section,
        0,
        section.Size(),
        key,
        counter
    );

    OPENSSL_cleanse(counter.data(), counter.size());

    if (!opened)
        return false;

    section_index_ = section.SectionIndex();
    return true;
}

bool NcaCtrSectionReader::Open(
    NcaSectionReader& section,
    const NcaSection& nca_section,
    const NcaFsHeaderEntryInspection& fs_header,
    const std::array<std::uint8_t, AesCtrKeySize>& key
) {
    Close();

    if (!section.IsOpen() ||
        !nca_section.present ||
        nca_section.size == 0) {
        return false;
    }

    // Un NCA contiene cuatro entradas de sección como máximo.
    if (section.SectionIndex() >= 4 ||
        fs_header.section_index != section.SectionIndex()) {
        return false;
    }

    // El objeto NcaSection debe ser exactamente el que abrió el lector.
    if (nca_section.offset != section.NcaOffsetInNca() ||
        nca_section.size != section.Size()) {
        return false;
    }

    // No se descifra con headers cuyo hash no fue validado.
    if (!fs_header.hash_valid ||
        !fs_header.header.valid ||
        !fs_header.header.info.supported) {
        return false;
    }

    // Esta implementación solo cubre AES-CTR estándar.
    // AES-CTR-Ex y variantes quedan fuera deliberadamente.
    if (fs_header.header.info.encryption_type !=
        NcaFsEncryptionType::AesCtr) {
        return false;
    }

    return Open(
        section,
        nca_section.offset,
        fs_header.header.info.section_ctr,
        key
    );
}

void NcaCtrSectionReader::Close() {
    reader_.Close();
    section_index_ = 0xFF;
}

bool NcaCtrSectionReader::IsOpen() const {
    return reader_.IsOpen();
}

std::uint64_t NcaCtrSectionReader::Size() const {
    return reader_.Size();
}

std::uint8_t NcaCtrSectionReader::SectionIndex() const {
    return IsOpen() ? section_index_ : 0xFF;
}

bool NcaCtrSectionReader::Read(
    std::uint64_t offset,
    std::uint8_t* destination,
    std::size_t length
) const {
    if (!IsOpen())
        return false;

    if (offset > reader_.Size() ||
        static_cast<std::uint64_t>(length) > reader_.Size() - offset) {
        return false;
    }

    if (length == 0)
        return true;

    if (destination == nullptr || length > NcaCtrMaxReadSize)
        return false;

    // Temporal privado por llamada: evita exponer plaintext parcial
    // y evita compartir un staging buffer entre lecturas concurrentes.
    std::array<std::uint8_t, NcaCtrMaxReadSize> staging{};

    const bool success = reader_.Read(
        offset,
        staging.data(),
        length
    );

    if (success)
        std::copy_n(staging.data(), length, destination);

    OPENSSL_cleanse(staging.data(), staging.size());
    return success;
}

} // namespace Nexora::Loader
