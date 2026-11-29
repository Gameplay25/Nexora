#include "loader/file_reader.h"
#include "loader/xci_parser.h"

#include <cstdint>
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <openssl/evp.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: nexora_xci_real_file_test <archivo.xci>\n";
        return 1;
    }

    Nexora::Loader::FileReader reader;

    std::cout << "NEXORA: abriendo XCI real...\n";

    if (!reader.Open(argv[1])) {
        std::cerr << "ERROR: no se pudo abrir el archivo\n";
        return 2;
    }

    std::cout << "Archivo abierto correctamente\n";
    std::cout << "Tamano: " << reader.Size() << " bytes\n";

    std::uint8_t magic[4]{};

    if (!reader.Read(0x100, magic, sizeof(magic))) {
        std::cerr << "ERROR: no se pudo leer la firma\n";
        return 3;
    }

    std::cout << "Firma XCI: "
              << static_cast<char>(magic[0])
              << static_cast<char>(magic[1])
              << static_cast<char>(magic[2])
              << static_cast<char>(magic[3]) << "\n";

    std::cout << "Analizando estructura XCI...\n";

    const auto result = Nexora::Loader::ParseXci(reader);

    if (!result.valid) {
        std::cerr << "XCI INVALIDO: " << result.error << "\n";
        return 4;
    }

    std::cout << "\n========== RESULTADO XCI ==========\n";
    std::cout << "XCI valido: SI\n";
    std::cout << "Offset HFS0: " << result.hfs0_offset << "\n";
    std::cout << "Cabecera HFS0: " << result.hfs0_header_size << "\n";
    std::cout << "Entradas raiz: " << result.hfs0.entries.size() << "\n";
    std::cout << "Particiones reconocidas: "
              << result.partitions.size() << "\n";

    for (const auto& partition : result.partitions) {
        std::cout << "\nParticion: " << partition.name << "\n";
        std::cout << "  Tamano: " << partition.size << " bytes\n";
        std::cout << "  Archivos: "
                  << partition.hfs0.entries.size() << "\n";
        std::cout << "  NCA reconocidos: "
                  << partition.nca_files.size() << "\n";

        for (const auto& entry : partition.hfs0.entries) {
            if (entry.hashed_size > 0 && entry.hash.size() == 32 &&
                entry.hashed_size <= entry.size) {
                std::vector<std::uint8_t> hash_data(entry.hashed_size);
                std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
                unsigned int digest_size = 0;

                const std::uint64_t hash_offset =
                    partition.offset + partition.hfs0.data_offset +
                    entry.offset;

                const bool read_ok = reader.Read(
                    hash_offset, hash_data.data(), hash_data.size()
                );

                const bool hash_ok = read_ok &&
                    EVP_Digest(
                        hash_data.data(), hash_data.size(),
                        digest.data(), &digest_size,
                        EVP_sha256(), nullptr
                    ) == 1 &&
                    digest_size == 32 &&
                    std::equal(
                        digest.begin(), digest.begin() + 32,
                        entry.hash.begin()
                    );

                std::cout << "    SHA-256 HFS0: "
                          << (hash_ok ? "VALIDO" : "NO COINCIDE")
                          << " | " << entry.name << "\\n";
            } else {
                std::cout << "    SHA-256 HFS0: NO VERIFICABLE"
                          << " | " << entry.name << "\\n";
            }
            const std::uint64_t absolute =
                partition.offset +
                partition.hfs0.data_offset +
                entry.offset;

            std::uint8_t first[4]{};
            std::uint8_t nca_magic[4]{};

            const bool first_ok =
                entry.size >= 4 &&
                reader.Read(absolute, first, sizeof(first));

            const bool nca_ok =
                entry.size >= 0x204 &&
                reader.Read(absolute + 0x200, nca_magic, sizeof(nca_magic));

            std::cout << "    Archivo: " << entry.name
                      << " | " << entry.size << " bytes"
                      << " | hashed_size: " << entry.hashed_size
                      << " | hash almacenado: " << entry.hash.size()
                      << " bytes";

            if (first_ok) {
                std::cout << " | Inicio: "
                          << static_cast<char>(first[0])
                          << static_cast<char>(first[1])
                          << static_cast<char>(first[2])
                          << static_cast<char>(first[3]);
            }

            if (nca_ok) {
                std::cout << " | +0x200: "
                          << static_cast<char>(nca_magic[0])
                          << static_cast<char>(nca_magic[1])
                          << static_cast<char>(nca_magic[2])
                          << static_cast<char>(nca_magic[3]);
            }

            std::cout << "\\n";
        }

        for (const auto& nca : partition.nca_files) {
            std::cout << "    " << nca.name
                      << " | " << nca.size << " bytes\n";
        }
    }

    std::cout << "\nNEXORA: inspeccion XCI completada\n";
    return 0;
}
