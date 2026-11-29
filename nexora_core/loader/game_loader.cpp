#include "game_loader.h"

#include "nsp_nca_inspector.h"
#include "nsp_parser.h"
#include "xci_nca_inspector.h"
#include "xci_parser.h"

#include <algorithm>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

namespace Nexora::Loader {

GameLoadResult LoadGame(
    FileReader& reader,
    const KeyManager& key_manager
) {
    GameLoadResult result;

    if (!reader.IsOpen()) {
        result.error = "El archivo no esta abierto";
        return result;
    }

    result.file_size = reader.Size();

    constexpr std::size_t HeaderSize = 0x204;
    const std::size_t read_size = static_cast<std::size_t>(
        std::min<std::uint64_t>(result.file_size, HeaderSize)
    );

    std::vector<std::uint8_t> header;

    try {
        if (!reader.Read(0, read_size, header)) {
            result.error = "No se pudo leer la cabecera del archivo";
            return result;
        }

        result.format = DetectFormat(header);

        if (result.format != FileFormat::Xci &&
            result.format != FileFormat::Pfs0) {
            result.error = "Formato no soportado por el cargador de juegos";
            return result;
        }

        if (key_manager.GetHeaderKey() == nullptr) {
            result.error = "No hay una clave de cabecera NCA cargada";
            return result;
        }

        if (result.format == FileFormat::Xci) {
            const XciResult xci = ParseXci(reader);

            if (!xci.valid) {
                result.error = xci.error.empty()
                    ? "No se pudo analizar el archivo XCI"
                    : xci.error;
                return result;
            }

            XciNcaInspectionResult inspected =
                InspectXciNcaFiles(reader, xci, key_manager);

            if (!inspected.success) {
                result.error = inspected.error.empty()
                    ? "Fallo al inspeccionar los NCA del XCI"
                    : inspected.error;
                return result;
            }

            result.files.reserve(inspected.files.size());

            for (auto& source : inspected.files) {
                GameNcaInspection entry;
                entry.partition_name = std::move(source.partition_name);
                entry.file_name = std::move(source.file_name);
                entry.offset = source.offset;
                entry.size = source.size;
                entry.inspection = std::move(source.inspection);
                result.files.push_back(std::move(entry));
            }

            result.inspected_count = inspected.inspected_count;
            result.valid_count = inspected.valid_count;
            result.invalid_count = inspected.invalid_count;
        } else {
            const NspResult nsp = ParseNsp(reader);

            if (!nsp.valid) {
                result.error = nsp.error.empty()
                    ? "No se pudo analizar el paquete NSP"
                    : nsp.error;
                return result;
            }

            NspNcaInspectionResult inspected =
                InspectNspNcaFiles(reader, nsp, key_manager);

            if (!inspected.success) {
                result.error = inspected.error.empty()
                    ? "Fallo al inspeccionar los NCA del NSP"
                    : inspected.error;
                return result;
            }

            result.files.reserve(inspected.files.size());

            for (auto& source : inspected.files) {
                GameNcaInspection entry;
                entry.file_name = std::move(source.file_name);
                entry.offset = source.offset;
                entry.size = source.size;
                entry.inspection = std::move(source.inspection);
                result.files.push_back(std::move(entry));
            }

            result.inspected_count = inspected.inspected_count;
            result.valid_count = inspected.valid_count;
            result.invalid_count = inspected.invalid_count;
        }

        result.success = true;
    } catch (const std::bad_alloc&) {
        result.files.clear();
        result.inspected_count = 0;
        result.valid_count = 0;
        result.invalid_count = 0;
        result.error = "Memoria insuficiente durante la carga";
    } catch (const std::length_error&) {
        result.files.clear();
        result.inspected_count = 0;
        result.valid_count = 0;
        result.invalid_count = 0;
        result.error = "El resultado de carga supera los limites permitidos";
    }

    return result;
}

}
