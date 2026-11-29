#include "nsp_parser.h"
#include "file_reader.h"

#include <array>
#include <new>
#include <stdexcept>
#include <utility>

namespace Nexora::Loader {

namespace {

constexpr std::uint64_t NcaSignatureOffset = 0x200;
constexpr std::uint64_t NcaMinimumSize = 0x204;

NspResult Failure(const char* message) {
    NspResult result;
    result.error = message;
    return result;
}

bool IsNcaSignature(const std::uint8_t* data) {
    return data[0] == 'N' &&
           data[1] == 'C' &&
           data[2] == 'A' &&
           (data[3] == '0' || data[3] == '2' || data[3] == '3');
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

}

NspResult ParseNsp(
    FileReader& reader,
    std::uint64_t file_offset,
    std::uint64_t package_size
) {
    if (!reader.IsOpen()) {
        return Failure("Archivo no abierto");
    }

    if (file_offset > reader.Size()) {
        return Failure("Offset NSP fuera del archivo");
    }

    const std::uint64_t available =
        reader.Size() - file_offset;

    if (package_size == 0) {
        package_size = available;
    }

    if (package_size > available) {
        return Failure("Region NSP fuera de los limites");
    }

    try {
        Pfs0Result pfs0 = ParsePfs0(
            reader,
            file_offset,
            package_size
        );

        if (!pfs0.valid) {
            return Failure(pfs0.error.c_str());
        }

        NspResult result;
        result.pfs0_offset = file_offset;
        result.package_size = package_size;
        result.pfs0 = std::move(pfs0);

        result.nca_files.reserve(result.pfs0.entries.size());

        for (const Pfs0Entry& entry : result.pfs0.entries) {
            const bool named_nca = HasNcaExtension(entry.name);
            bool signature_nca = false;

            if (!named_nca && entry.size >= NcaMinimumSize) {
                const std::uint64_t nca_offset =
                    file_offset +
                    result.pfs0.data_offset +
                    entry.offset;

                std::array<std::uint8_t, 4> signature{};

                if (!reader.Read(
                        nca_offset + NcaSignatureOffset,
                        signature.data(),
                        signature.size()
                    )) {
                    return Failure(
                        "No se pudo leer la firma de un archivo NSP interno"
                    );
                }

                signature_nca = IsNcaSignature(signature.data());
            }

            if (!named_nca && !signature_nca) {
                continue;
            }

            NspNcaFile nca;
            nca.name = entry.name;
            nca.offset =
                file_offset +
                result.pfs0.data_offset +
                entry.offset;
            nca.size = entry.size;

            result.nca_files.push_back(std::move(nca));
        }

        if (result.nca_files.empty()) {
            return Failure("No se encontraron archivos NCA en el paquete");
        }

        result.valid = true;
        return result;

    } catch (const std::bad_alloc&) {
        return Failure("Memoria insuficiente al explorar el paquete NSP");
    } catch (const std::length_error&) {
        return Failure("Estructura del paquete NSP demasiado grande");
    }
}

}
