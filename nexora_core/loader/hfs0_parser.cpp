#include "hfs0_parser.h"
#include "file_reader.h"

#include <cstdint>
#include <cstddef>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

namespace Nexora::Loader {

namespace {

constexpr std::uint64_t HeaderSize = 0x10;
constexpr std::uint64_t EntrySize = 0x40;
constexpr std::uint32_t MaxEntries = 65536;
constexpr std::uint32_t MaxStringTableSize = 16 * 1024 * 1024;

Hfs0Result Failure(const char* message) {
    Hfs0Result result;
    result.error = message;
    return result;
}

bool ReadU32(
    const std::vector<std::uint8_t>& data,
    std::uint64_t offset,
    std::uint32_t& value
) {
    if (offset > data.size() || data.size() - offset < 4) {
        return false;
    }

    value =
        static_cast<std::uint32_t>(data[offset]) |
        (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(data[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(data[offset + 3]) << 24);

    return true;
}

bool ReadU64(
    const std::vector<std::uint8_t>& data,
    std::uint64_t offset,
    std::uint64_t& value
) {
    if (offset > data.size() || data.size() - offset < 8) {
        return false;
    }

    value = 0;

    for (unsigned int i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(data[offset + i]) << (i * 8);
    }

    return true;
}

bool ReadHeader(
    const std::vector<std::uint8_t>& data,
    std::uint32_t& file_count,
    std::uint32_t& string_table_size
) {
    if (data.size() < HeaderSize) {
        return false;
    }

    if (data[0] != 'H' || data[1] != 'F' ||
        data[2] != 'S' || data[3] != '0') {
        return false;
    }

    return ReadU32(data, 4, file_count) &&
           ReadU32(data, 8, string_table_size);
}

Hfs0Result ParseTables(
    const std::vector<std::uint8_t>& entries_data,
    const std::vector<std::uint8_t>& names_data,
    std::uint32_t file_count,
    std::uint64_t data_offset,
    std::uint64_t payload_size
) {
    Hfs0Result result;
    result.data_offset = data_offset;
    result.entries.reserve(file_count);

    std::uint64_t previous_end = 0;

    for (std::uint32_t i = 0; i < file_count; ++i) {
        const std::uint64_t base =
            static_cast<std::uint64_t>(i) * EntrySize;

        std::uint64_t offset = 0;
        std::uint64_t size = 0;
        std::uint32_t name_offset = 0;
        std::uint32_t hashed_size = 0;

        if (!ReadU64(entries_data, base, offset) ||
            !ReadU64(entries_data, base + 8, size) ||
            !ReadU32(entries_data, base + 16, name_offset) ||
            !ReadU32(entries_data, base + 20, hashed_size)) {
            return Failure("Entrada HFS0 incompleta");
        }

        if (name_offset >= names_data.size()) {
            return Failure("Desplazamiento de nombre invalido");
        }

        if (offset > payload_size || size > payload_size - offset) {
            return Failure("Archivo interno fuera de los limites");
        }

        if (i > 0 && offset < previous_end) {
            return Failure("Entradas HFS0 desordenadas o solapadas");
        }

        previous_end = offset + size;

        if (hashed_size > size) {
            return Failure("Region de hash mayor que el archivo");
        }

        std::uint64_t name_end = name_offset;

        while (name_end < names_data.size() &&
               names_data[name_end] != 0) {
            ++name_end;
        }

        if (name_end == names_data.size()) {
            return Failure("Nombre sin terminacion nula");
        }

        if (name_end == name_offset) {
            return Failure("Nombre de archivo vacio");
        }

        Hfs0Entry entry;

        entry.name.assign(
            reinterpret_cast<const char*>(
                names_data.data() + name_offset
            ),
            static_cast<std::size_t>(name_end - name_offset)
        );

        entry.offset = offset;
        entry.size = size;
        entry.hashed_size = hashed_size;

        constexpr std::uint64_t HashOffset = 0x20;
        constexpr std::uint64_t HashSize = 0x20;

        entry.hash.assign(
            entries_data.begin() + static_cast<std::ptrdiff_t>(base + HashOffset),
            entries_data.begin() + static_cast<std::ptrdiff_t>(
                base + HashOffset + HashSize
            )
        );

        result.entries.push_back(std::move(entry));
    }

    result.valid = true;
    return result;
}

}

Hfs0Result ParseHfs0(
    FileReader& reader,
    std::uint64_t file_offset,
    std::uint64_t region_size
) {
    if (!reader.IsOpen()) {
        return Failure("Archivo no abierto");
    }

    if (file_offset > reader.Size()) {
        return Failure("Offset HFS0 fuera del archivo");
    }

    const std::uint64_t available = reader.Size() - file_offset;

    if (region_size == 0) {
        region_size = available;
    }

    if (region_size > available || region_size < HeaderSize) {
        return Failure("Region HFS0 fuera de los limites");
    }

    std::vector<std::uint8_t> header;

    if (!reader.Read(file_offset, HeaderSize, header)) {
        return Failure("No se pudo leer la cabecera HFS0");
    }

    std::uint32_t file_count = 0;
    std::uint32_t string_table_size = 0;

    if (!ReadHeader(header, file_count, string_table_size)) {
        return Failure("Firma HFS0 invalida o cabecera ilegible");
    }

    if (file_count > MaxEntries) {
        return Failure("Cantidad de entradas excesiva");
    }

    if (string_table_size > MaxStringTableSize) {
        return Failure("Tabla de nombres excesiva");
    }

    const std::uint64_t entries_size =
        static_cast<std::uint64_t>(file_count) * EntrySize;

    if (entries_size > region_size - HeaderSize) {
        return Failure("Tabla de entradas truncada");
    }

    const std::uint64_t names_offset =
        HeaderSize + entries_size;

    if (string_table_size > region_size - names_offset) {
        return Failure("Tabla de nombres truncada");
    }

    const std::uint64_t data_offset =
        names_offset + string_table_size;

    const std::uint64_t payload_size =
        region_size - data_offset;

    std::vector<std::uint8_t> entries_data;
    std::vector<std::uint8_t> names_data;

    if (!reader.Read(
            file_offset + HeaderSize,
            static_cast<std::size_t>(entries_size),
            entries_data)) {
        return Failure("No se pudo leer la tabla de entradas");
    }

    if (!reader.Read(
            file_offset + names_offset,
            string_table_size,
            names_data)) {
        return Failure("No se pudo leer la tabla de nombres");
    }

    try {
        return ParseTables(
            entries_data,
            names_data,
            file_count,
            data_offset,
            payload_size
        );
    } catch (const std::bad_alloc&) {
        return Failure("Memoria insuficiente al procesar HFS0");
    } catch (const std::length_error&) {
        return Failure("Estructura HFS0 demasiado grande");
    }
}

}
