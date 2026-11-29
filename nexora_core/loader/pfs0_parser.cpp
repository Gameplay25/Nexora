#include "pfs0_parser.h"
#include "file_reader.h"
#include "nca_section_reader.h"

#include <limits>
#include <utility>

namespace Nexora::Loader {

namespace {

constexpr std::uint32_t MaxEntries = 65536;
constexpr std::uint64_t HeaderSize = 0x10;
constexpr std::uint64_t EntrySize = 0x18;
constexpr std::uint32_t MaxStringTableSize = 16 * 1024 * 1024;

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

Pfs0Result Failure(const char* message) {
    Pfs0Result result;
    result.error = message;
    return result;
}

bool ReadHeader(
    const std::vector<std::uint8_t>& data,
    std::uint32_t& file_count,
    std::uint32_t& string_table_size
) {
    if (data.size() < HeaderSize) {
        return false;
    }

    if (data[0] != 'P' || data[1] != 'F' ||
        data[2] != 'S' || data[3] != '0') {
        return false;
    }

    return ReadU32(data, 4, file_count) &&
           ReadU32(data, 8, string_table_size);
}

Pfs0Result ParseTables(
    const std::vector<std::uint8_t>& entries_data,
    const std::vector<std::uint8_t>& names_data,
    std::uint32_t file_count,
    std::uint64_t data_offset,
    std::uint64_t payload_size
) {
    Pfs0Result result;
    result.data_offset = data_offset;
    result.entries.reserve(file_count);

    for (std::uint32_t i = 0; i < file_count; ++i) {
        const std::uint64_t entry_offset =
            static_cast<std::uint64_t>(i) * EntrySize;

        std::uint64_t offset = 0;
        std::uint64_t size = 0;
        std::uint32_t name_offset = 0;

        if (!ReadU64(entries_data, entry_offset, offset) ||
            !ReadU64(entries_data, entry_offset + 8, size) ||
            !ReadU32(entries_data, entry_offset + 16, name_offset)) {
            return Failure("Entrada PFS0 incompleta");
        }

        if (name_offset >= names_data.size()) {
            return Failure("Desplazamiento de nombre invalido");
        }

        if (offset > payload_size || size > payload_size - offset) {
            return Failure("Archivo interno fuera de los limites");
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

        Pfs0Entry entry;

        entry.name.assign(
            reinterpret_cast<const char*>(
                names_data.data() + name_offset
            ),
            static_cast<std::size_t>(name_end - name_offset)
        );

        entry.offset = offset;
        entry.size = size;

        result.entries.push_back(std::move(entry));
    }

    result.valid = true;
    return result;
}

}

Pfs0Result ParsePfs0(
    const std::vector<std::uint8_t>& data
) {
    if (data.size() < HeaderSize) {
        return Failure("Cabecera PFS0 incompleta");
    }

    std::uint32_t file_count = 0;
    std::uint32_t string_table_size = 0;

    if (!ReadHeader(data, file_count, string_table_size)) {
        return Failure("Firma PFS0 invalida o cabecera ilegible");
    }

    if (file_count > MaxEntries) {
        return Failure("Cantidad de entradas excesiva");
    }

    if (string_table_size > MaxStringTableSize) {
        return Failure("Tabla de nombres excesiva");
    }

    const std::uint64_t entries_size =
        static_cast<std::uint64_t>(file_count) * EntrySize;

    if (entries_size > data.size() - HeaderSize) {
        return Failure("Tabla de entradas truncada");
    }

    const std::uint64_t string_table_offset =
        HeaderSize + entries_size;

    if (string_table_size > data.size() - string_table_offset) {
        return Failure("Tabla de nombres truncada");
    }

    const std::uint64_t data_offset =
        string_table_offset + string_table_size;

    const std::uint64_t payload_size =
        data.size() - data_offset;

    std::vector<std::uint8_t> entries_data(
        data.begin() + HeaderSize,
        data.begin() + string_table_offset
    );

    std::vector<std::uint8_t> names_data(
        data.begin() + string_table_offset,
        data.begin() + data_offset
    );

    return ParseTables(
        entries_data,
        names_data,
        file_count,
        data_offset,
        payload_size
    );
}

Pfs0Result ParsePfs0(
    FileReader& reader,
    std::uint64_t file_offset,
    std::uint64_t region_size
) {
    if (!reader.IsOpen()) {
        return Failure("Archivo no abierto");
    }

    if (file_offset > reader.Size()) {
        return Failure("Offset PFS0 fuera del archivo");
    }

    const std::uint64_t available =
        reader.Size() - file_offset;

    if (region_size == 0) {
        region_size = available;
    }

    if (region_size > available || region_size < HeaderSize) {
        return Failure("Region PFS0 fuera de los limites");
    }

    std::vector<std::uint8_t> header;

    if (!reader.Read(file_offset, HeaderSize, header)) {
        return Failure("No se pudo leer la cabecera PFS0");
    }

    std::uint32_t file_count = 0;
    std::uint32_t string_table_size = 0;

    if (!ReadHeader(header, file_count, string_table_size)) {
        return Failure("Firma PFS0 invalida o cabecera ilegible");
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

    const std::uint64_t string_table_offset =
        HeaderSize + entries_size;

    if (string_table_size > region_size - string_table_offset) {
        return Failure("Tabla de nombres truncada");
    }

    const std::uint64_t data_offset =
        string_table_offset + string_table_size;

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
            file_offset + string_table_offset,
            string_table_size,
            names_data)) {
        return Failure("No se pudo leer la tabla de nombres");
    }

    return ParseTables(
        entries_data,
        names_data,
        file_count,
        data_offset,
        payload_size
    );
}


Pfs0Result ParsePfs0(
    NcaSectionReader& reader,
    std::uint64_t region_size
) {
    if (!reader.IsOpen()) {
        return Failure("Seccion NCA no abierta");
    }

    const std::uint64_t available = reader.Size();

    if (region_size == 0) {
        region_size = available;
    }

    if (region_size > available || region_size < HeaderSize) {
        return Failure("Region PartitionFS fuera de los limites");
    }

    std::vector<std::uint8_t> header;

    if (!reader.Read(0, static_cast<std::size_t>(HeaderSize), header)) {
        return Failure("No se pudo leer la cabecera PartitionFS");
    }

    std::uint32_t file_count = 0;
    std::uint32_t string_table_size = 0;

    if (!ReadHeader(header, file_count, string_table_size)) {
        return Failure("Firma PartitionFS invalida o cabecera ilegible");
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

    const std::uint64_t string_table_offset =
        HeaderSize + entries_size;

    if (string_table_size > region_size - string_table_offset) {
        return Failure("Tabla de nombres truncada");
    }

    const std::uint64_t data_offset =
        string_table_offset + string_table_size;

    const std::uint64_t payload_size =
        region_size - data_offset;

    std::vector<std::uint8_t> entries_data;
    std::vector<std::uint8_t> names_data;

    if (!reader.Read(
            HeaderSize,
            static_cast<std::size_t>(entries_size),
            entries_data)) {
        return Failure("No se pudo leer la tabla PartitionFS");
    }

    if (!reader.Read(
            string_table_offset,
            static_cast<std::size_t>(string_table_size),
            names_data)) {
        return Failure("No se pudo leer la tabla de nombres PartitionFS");
    }

    return ParseTables(
        entries_data,
        names_data,
        file_count,
        data_offset,
        payload_size
    );
}

}
