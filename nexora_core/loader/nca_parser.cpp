#include "nca_parser.h"

#include <cstddef>
#include <cstdint>

namespace Nexora::Loader {

namespace {

bool IsNcaMagic(const std::uint8_t* data) {
    return data[0] == 'N' &&
           data[1] == 'C' &&
           data[2] == 'A' &&
           (data[3] == '0' ||
            data[3] == '2' ||
            data[3] == '3');
}

std::uint32_t ReadU32(
    const std::uint8_t* data,
    std::size_t offset
) {
    return static_cast<std::uint32_t>(data[offset]) |
           (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(data[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(data[offset + 3]) << 24);
}

std::uint64_t ReadU64(
    const std::uint8_t* data,
    std::size_t offset
) {
    std::uint64_t value = 0;

    for (std::size_t i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(data[offset + i])
                 << (i * 8);
    }

    return value;
}

} // namespace

NcaResult ParseNcaHeader(
    const NcaMetadataBuffer& header,
    std::uint64_t available_size
) {
    NcaResult result;

    if (available_size < NcaFullHeaderSize) {
        result.error =
            "El NCA es demasiado pequeno para contener una cabecera completa";
        return result;
    }

    if (!IsNcaMagic(header.data() + 0x200)) {
        result.error = "Firma NCA incorrecta";
        return result;
    }

    const std::uint8_t distribution_type = header[0x204];
    const std::uint8_t content_type = header[0x205];

    if (distribution_type > 1) {
        result.error = "Tipo de distribucion NCA no valido";
        return result;
    }

    if (content_type > 5) {
        result.error = "Tipo de contenido NCA no valido";
        return result;
    }

    NcaInfo info;

    info.magic.assign(
        reinterpret_cast<const char*>(header.data() + 0x200),
        4
    );

    info.distribution_type = distribution_type;
    info.content_type = content_type;
    info.key_generation_old = header[0x206];
    info.key_area_encryption_key_index = header[0x207];

    info.declared_size = ReadU64(header.data(), 0x208);
    info.title_id = ReadU64(header.data(), 0x210);

    info.content_index = ReadU32(header.data(), 0x218);
    info.sdk_addon_version = ReadU32(header.data(), 0x21C);

    info.key_generation = header[0x220];
    info.signature_key_generation = header[0x221];

    for (std::size_t i = 0; i < info.rights_id.size(); ++i) {
        info.rights_id[i] = header[0x230 + i];
    }

    if (info.declared_size < NcaFullHeaderSize) {
        result.error =
            "El tamano declarado NCA es menor que su cabecera";
        return result;
    }

    if (info.declared_size > available_size) {
        result.error =
            "El NCA declara un tamano superior al rango disponible";
        return result;
    }

    for (std::size_t i = 0; i < info.sections.size(); ++i) {
        const std::size_t entry_offset = 0x240 + i * 0x10;

        const std::uint32_t start =
            ReadU32(header.data(), entry_offset);

        const std::uint32_t end =
            ReadU32(header.data(), entry_offset + 4);

        if (start == 0 && end == 0) {
            continue;
        }

        if (start == 0 || end == 0 || start >= end) {
            result.error = "Entrada de seccion NCA no valida";
            return result;
        }

        const std::uint64_t section_start =
            static_cast<std::uint64_t>(start) * 0x200;

        const std::uint64_t section_end =
            static_cast<std::uint64_t>(end) * 0x200;

        if (section_start < NcaFullHeaderSize ||
            section_end > info.declared_size) {
            result.error = "Seccion NCA fuera de los limites declarados";
            return result;
        }

        info.sections[i].media_start_offset = start;
        info.sections[i].media_end_offset = end;
        info.sections[i].offset = section_start;
        info.sections[i].size = section_end - section_start;
        info.sections[i].present = true;
    }

    for (std::size_t i = 0; i < info.sections.size(); ++i) {
        if (!info.sections[i].present) {
            continue;
        }

        const std::uint64_t a_start = info.sections[i].offset;
        const std::uint64_t a_end =
            a_start + info.sections[i].size;

        for (std::size_t j = i + 1; j < info.sections.size(); ++j) {
            if (!info.sections[j].present) {
                continue;
            }

            const std::uint64_t b_start = info.sections[j].offset;
            const std::uint64_t b_end =
                b_start + info.sections[j].size;

            if (a_start < b_end && b_start < a_end) {
                result.error = "Las secciones NCA se solapan";
                return result;
            }
        }
    }

    result.info = info;
    result.valid = true;
    return result;
}

NcaResult ParseNca(
    FileReader& reader,
    std::uint64_t offset,
    std::uint64_t size
) {
    NcaResult result;

    if (!reader.IsOpen()) {
        result.error = "El archivo no esta abierto";
        return result;
    }

    if (offset > reader.Size() ||
        size > reader.Size() - offset) {
        result.error = "El rango NCA esta fuera del archivo";
        return result;
    }

    if (size < NcaFullHeaderSize) {
        result.error =
            "El NCA es demasiado pequeno para contener una cabecera completa";
        return result;
    }

    NcaMetadataBuffer header{};

    if (!reader.Read(offset, header.data(), header.size())) {
        result.error = "No se pudieron leer los metadatos NCA";
        return result;
    }

    return ParseNcaHeader(header, size);
}

} // namespace Nexora::Loader
