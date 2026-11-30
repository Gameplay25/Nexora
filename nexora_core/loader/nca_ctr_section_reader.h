#pragma once

#include "aes_ctr_reader.h"
#include "nca_fs_header_inspector.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace Nexora::Loader {

constexpr std::size_t NcaCtrMaxReadSize = 16 * 1024;

bool BuildNcaCtrCounter(
    const std::array<std::uint8_t, 8>& section_ctr,
    std::uint64_t section_offset_in_nca,
    std::array<std::uint8_t, AesCtrCounterSize>& counter
);

class NcaCtrSectionReader {
public:
    NcaCtrSectionReader() = default;
    ~NcaCtrSectionReader();

    NcaCtrSectionReader(const NcaCtrSectionReader&) = delete;
    NcaCtrSectionReader& operator=(const NcaCtrSectionReader&) = delete;

    bool Open(
        NcaSectionReader& section,
        std::uint64_t section_offset_in_nca,
        const std::array<std::uint8_t, 8>& section_ctr,
        const std::array<std::uint8_t, AesCtrKeySize>& key
    );

    // Entrada validada: vincula la sección NCA con su FS Header.
    // Exige índice, offset, tamaño, hash y AES-CTR normal coincidentes.
    bool Open(
        NcaSectionReader& section,
        const NcaSection& nca_section,
        const NcaFsHeaderEntryInspection& fs_header,
        const std::array<std::uint8_t, AesCtrKeySize>& key
    );

    void Close();
    bool IsOpen() const;
    std::uint64_t Size() const;
    std::uint8_t SectionIndex() const;

    // Máximo 16 KiB por operación.
    // No modifica destination si falla la lectura.
    bool Read(
        std::uint64_t offset,
        std::uint8_t* destination,
        std::size_t length
    ) const;

private:
    AesCtrReader reader_;
    std::uint8_t section_index_ = 0xFF;
};

} // namespace Nexora::Loader
