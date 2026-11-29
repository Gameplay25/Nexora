#include "xci_nca_inspector.h"

#include "file_reader.h"

#include <new>
#include <stdexcept>
#include <utility>

namespace Nexora::Loader {

XciNcaInspectionResult InspectXciNcaFiles(
    FileReader& reader,
    const XciResult& xci,
    const KeyManager& key_manager
) {
    XciNcaInspectionResult result;

    if (!reader.IsOpen()) {
        result.error = "El archivo no esta abierto";
        return result;
    }

    if (!xci.valid) {
        result.error = "El resultado XCI no es valido";
        return result;
    }

    const NcaHeaderKey* key = key_manager.GetHeaderKey();

    if (key == nullptr) {
        result.error = "No hay una clave de cabecera NCA cargada";
        return result;
    }

    try {
        std::size_t total_files = 0;

        for (const XciPartition& partition : xci.partitions) {
            if (partition.nca_files.size() >
                result.files.max_size() - total_files) {
                result.error = "Demasiados archivos NCA";
                return result;
            }

            total_files += partition.nca_files.size();
        }

        result.files.reserve(total_files);

        for (const XciPartition& partition : xci.partitions) {
            for (const XciNcaFile& nca : partition.nca_files) {
                XciNcaInspection entry;

                entry.partition_name = partition.name;
                entry.file_name = nca.name;
                entry.offset = nca.offset;
                entry.size = nca.size;

                if (nca.offset > reader.Size() ||
                    nca.size > reader.Size() - nca.offset) {
                    entry.inspection.error =
                        "El rango NCA esta fuera del archivo";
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
