#include <cstdint>
#include <iostream>

#include "cpu/cpu_state.h"

int main() {
    using namespace Nexora::CPU;

    CPUState cpu;

    if (cpu.ReadX(0) != 0) return 1;

    if (!cpu.WriteX(0, 0x123456789ABCDEF0ULL)) return 2;
    if (cpu.ReadX(0) != 0x123456789ABCDEF0ULL) return 3;

    std::cout << "Registros X de 64 bits: OK\n";

    if (!cpu.WriteW(1, 0xFEDCBA98U)) return 4;
    if (cpu.ReadW(1) != 0xFEDCBA98U) return 5;

    if (!cpu.WriteX(1, 0xFFFFFFFF12345678ULL)) return 6;
    if (!cpu.WriteW(1, 0xABCDEF01U)) return 7;
    if (cpu.ReadX(1) != 0x00000000ABCDEF01ULL) return 8;

    std::cout << "Registros W y extension a 64 bits: OK\n";

    if (cpu.WriteX(31, 1)) return 9;
    if (cpu.ReadX(31) != 0) return 10;

    std::cout << "Proteccion de indices invalidos: OK\n";

    cpu.SetStackPointer(0x0000007FFFFFF000ULL);
    cpu.SetProgramCounter(0x0000000010001000ULL);

    if (cpu.StackPointer() != 0x0000007FFFFFF000ULL) return 11;
    if (cpu.ProgramCounter() != 0x0000000010001000ULL) return 12;

    std::cout << "SP y PC independientes: OK\n";

    const ProcessorFlags flags{
        true,
        false,
        true,
        false
    };

    cpu.SetFlags(flags);

    if (!cpu.Flags().negative) return 13;
    if (cpu.Flags().zero) return 14;
    if (!cpu.Flags().carry) return 15;
    if (cpu.Flags().overflow) return 16;

    std::cout << "Banderas de estado NZCV: OK\n";

    cpu.Reset();

    if (cpu.ReadX(0) != 0) return 17;
    if (cpu.ReadX(1) != 0) return 18;
    if (cpu.StackPointer() != 0) return 19;
    if (cpu.ProgramCounter() != 0) return 20;

    if (cpu.Flags().negative ||
        cpu.Flags().zero ||
        cpu.Flags().carry ||
        cpu.Flags().overflow) return 21;

    std::cout << "Reinicio completo del procesador: OK\n";
    std::cout << "NEXORA CPU STATE: todas las pruebas superadas\n";

    return 0;
}
