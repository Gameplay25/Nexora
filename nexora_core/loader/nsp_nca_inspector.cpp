#include "nsp_nca_inspector.h"

#include "file_reader.h"

#include <new>
#include <stdexcept>
#include <utility>

namespace Nexora::Loader {

NspNcaInspectionResult InspectNspNcaFiles(
    FileReader& reader,
    const NspResult& nsp,
    const KeyManager& key_manager
) {
    NspNcaInspectionResult result;

    if (!reader.IsOpen()) {
        result.error = "El archivo no esta abierto";
        return result;
    }

    if (!nsp.valid) {
        result.error = "El resultado NSP no es valido";
        return result;
    }

    if (nsp.pfs0_offset > reader.Size() ||
        nsp.package_size > reader.Size() - nsp.pfs0_offset) {
        result.error = "La region NSP esta fuera del archivo";
        return result;
    }

    const NcaHeaderKey* key = key_manager.GetHeaderKey();

    if (key == nullptr) {
        result.error = "No hay una clave de cabecera NCA cargada";
        return result;
    }

    const std::uint64_t package_begin = nsp.pfs0_offset;
    const std::uint64_t package_end =
        package_begin + nsp.package_size;

    try {
        if (nsp.nca_files.size() > result.files.max_size()) {
            result.error = "Demasiados archivos NCA";
            return result;
        }

        result.files.reserve(nsp.nca_files.size());

        for (const NspNcaFile& nca : nsp.nca_files) {
            NspNcaInspection entry;

            entry.file_name = nca.name;
            entry.offset = nca.offset;
            entry.size = nca.size;

            if (nca.offset < package_begin ||
                nca.offset > package_end ||
                nca.size > package_end - nca.offset) {
                entry.inspection.error =
                    "El rango NCA esta fuera del paquete NSP";
            } else {
                entry.inspection = InspectNcaHeader(
                    reader,
                    nca.offset,
                    nca.size,
                    *key
                );
            }

            ++result.inspected_count;

            if (entry.inspection.success) {
                ++result.valid_count;
            } else {
                ++result.invalid_count;
            }

            result.files.push_back(std::move(entry));
        }
    } catch (const std::bad_alloc&) {
        result.files.clear();
        result.inspected_count = 0;
        result.valid_count = 0;
        result.invalid_count = 0;
        result.error = "Memoria insuficiente al inspeccionar archivos NCA";
        return result;
    } catch (const std::length_error&) {
        result.files.clear();
        result.inspected_count = 0;
        result.valid_count = 0;
        result.invalid_count = 0;
        result.error = "Demasiados archivos NCA para inspeccionar";
        return result;
    }

    result.success = true;
    return result;
}

}
