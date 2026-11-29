#include <iostream>
#include <cstdint>
#include <limits>

#include "memory/virtual_memory.h"

int main() {
    using namespace Nexora::Memory;

    VirtualMemory memory;

    VirtualMapping first{
        0x1000,
        0x8000,
        0x1000,
        MemoryPermission::Read | MemoryPermission::Write
    };

    if (!memory.AddMapping(first)) {
        std::cout << "ERROR: registro de mapeo\n";
        return 1;
    }

    std::cout << "Registro de mapeo: OK\n";

    std::uint64_t physical = 0;

    if (!memory.Translate(
            0x1120, 4,
            MemoryPermission::Read,
            physical) || physical != 0x8120) {
        std::cout << "ERROR: traduccion de direccion\n";
        return 1;
    }

    std::cout << "Traduccion virtual a fisica: OK\n";

    if (!memory.Translate(
            0x1120, 4,
            MemoryPermission::Write,
            physical)) {
        std::cout << "ERROR: permiso Write\n";
        return 1;
    }

    std::cout << "Control de permisos: OK\n";

    if (memory.Translate(
            0x1120, 4,
            MemoryPermission::Execute,
            physical)) {
        std::cout << "ERROR: permiso Execute no autorizado\n";
        return 1;
    }

    std::cout << "Rechazo de permisos no autorizados: OK\n";

    if (memory.Translate(
            0x1FFF, 2,
            MemoryPermission::Read,
            physical)) {
        std::cout << "ERROR: acceso fuera de rango\n";
        return 1;
    }

    std::cout << "Proteccion de limites: OK\n";

    if (memory.Translate(
            0x1000, 0,
            MemoryPermission::Read,
            physical)) {
        std::cout << "ERROR: longitud cero\n";
        return 1;
    }

    std::cout << "Rechazo de rangos vacios: OK\n";

    VirtualMapping overlap{
        0x1800,
        0xA000,
        0x100,
        MemoryPermission::Read
    };

    if (memory.AddMapping(overlap)) {
        std::cout << "ERROR: solapamiento aceptado\n";
        return 1;
    }

    std::cout << "Rechazo de solapamientos: OK\n";

    VirtualMapping adjacent{
        0x2000,
        0xA000,
        0x1000,
        MemoryPermission::Read
    };

    if (!memory.AddMapping(adjacent)) {
        std::cout << "ERROR: region contigua rechazada\n";
        return 1;
    }

    std::cout << "Aceptacion de regiones contiguas: OK\n";

    const auto max_address =
        std::numeric_limits<std::uint64_t>::max();

    VirtualMapping overflow{
        max_address - 3,
        0xC000,
        8,
        MemoryPermission::Read
    };

    if (memory.AddMapping(overflow)) {
        std::cout << "ERROR: desbordamiento virtual\n";
        return 1;
    }

    std::cout << "Proteccion contra desbordamiento: OK\n";

    if (memory.MappingCount() != 2) {
        std::cout << "ERROR: contador de mapeos\n";
        return 1;
    }

    std::cout << "Conteo de mapeos: OK\n";
    std::cout << "NEXORA VIRTUAL MEMORY: todas las pruebas superadas\n";

    return 0;
}
