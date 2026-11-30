#include <array>
#include <cerrno>
#include <cstdint>
#include <iostream>

#include "cpu/nce_executable_memory.h"

using namespace Nexora::CPU;

int main() {
    NceExecutableMemory memory;

    // Tamaño cero no debe reservar memoria.
    if (memory.Allocate(0) ||
        memory.LastStatus() !=
            NceExecutableMemoryStatus::InvalidSize) {
        return 1;
    }

    // Reserva inicial RW.
    if (!memory.Allocate(64) ||
        !memory.IsAllocated() ||
        !memory.IsWritable() ||
        memory.IsExecutable() ||
        memory.Capacity() != 64 ||
        memory.MappedSize() < 64) {
        return 2;
    }

    // No se permite una segunda reserva sobre el mismo objeto.
    if (memory.Allocate(64) ||
        memory.LastStatus() !=
            NceExecutableMemoryStatus::AlreadyAllocated) {
        return 3;
    }

    // Un bloque ARM64 mínimo: RET.
    constexpr std::uint32_t ret_instruction = 0xD65F03C0U;

    if (!memory.Write(
        0,
        &ret_instruction,
        sizeof(ret_instruction)
    )) {
        return 4;
    }

    if (memory.UsedSize() != sizeof(ret_instruction)) {
        return 5;
    }

    // Rechaza escrituras fuera de la capacidad solicitada.
    if (memory.Write(63, &ret_instruction, sizeof(ret_instruction)) ||
        memory.LastStatus() !=
            NceExecutableMemoryStatus::InvalidRange) {
        return 6;
    }

    // Una escritura válida sigue siendo posible antes del sellado.
    constexpr std::uint32_t nop_instruction = 0xD503201FU;

    if (!memory.Write(
        sizeof(ret_instruction),
        &nop_instruction,
        sizeof(nop_instruction)
    )) {
        return 7;
    }

    if (memory.UsedSize() != 8) {
        return 8;
    }

    // Sellado RW -> RX.
    if (!memory.Seal()) {
        const int error = memory.LastSystemError();

        if (error == EACCES || error == EPERM) {
            std::cout
                << "NCE EXECUTABLE MEMORY: SKIP\n"
                << "Android/kernel bloqueo RW -> RX. errno="
                << error << "\n";
            return 0;
        }

        std::cerr
            << "Fallo mprotect. errno="
            << error << "\n";
        return 9;
    }

    if (!memory.IsExecutable() ||
        memory.IsWritable() ||
        !memory.IsAllocated()) {
        return 10;
    }

    // No se permite volver a sellar.
    if (memory.Seal() ||
        memory.LastStatus() !=
            NceExecutableMemoryStatus::AlreadySealed) {
        return 11;
    }

    // No se permiten modificaciones después del sellado.
    if (memory.Write(
        0,
        &ret_instruction,
        sizeof(ret_instruction)
    ) || memory.LastStatus() !=
            NceExecutableMemoryStatus::NotWritable) {
        return 12;
    }

    std::cout << "Transición RW -> RX: OK\n";
    std::cout << "Protección contra escritura posterior: OK\n";

    memory.Release();

    if (memory.IsAllocated() ||
        memory.IsWritable() ||
        memory.IsExecutable() ||
        memory.Capacity() != 0 ||
        memory.UsedSize() != 0) {
        return 13;
    }

    std::cout << "Liberación de memoria: OK\n";
    std::cout << "NEXORA NCE EXECUTABLE MEMORY: PASS\n";
    return 0;
}
