#include <cstdint>
#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

bool RunTest(
    std::uint32_t opcode,
    std::uint64_t register_value,
    std::uint64_t expected_pc
) {
    CPUState state;

    const ProcessorFlags initial_flags{true, false, true, false};

    state.SetProgramCounter(0x1000);
    state.WriteX(0, register_value);
    state.WriteX(1, register_value);
    state.WriteX(2, register_value);
    state.WriteX(3, register_value);
    state.SetFlags(initial_flags);

    const auto instruction = ARM64Decoder::Decode(opcode);

    if (!instruction.IsValid() ||
        instruction.type != InstructionType::BranchCompareZero) {
        std::cerr << "Decodificacion incorrecta\n";
        return false;
    }

    if (!ARM64Interpreter::Execute(state, instruction)) {
        std::cerr << "Fallo de ejecucion\n";
        return false;
    }

    if (state.ProgramCounter() != expected_pc) {
        std::cerr << "PC incorrecto\n";
        return false;
    }

    const auto flags = state.Flags();

    if (flags.negative != initial_flags.negative ||
        flags.zero != initial_flags.zero ||
        flags.carry != initial_flags.carry ||
        flags.overflow != initial_flags.overflow) {
        std::cerr << "NZCV modificadas\n";
        return false;
    }

    return true;
}

int main() {
    // CBZ W0, +8: tomado
    if (!RunTest(0x34000040U, 0, 0x1008)) return 1;
    std::cout << "CBZ W32 tomado: OK\n";

    // CBZ W0, +8: no tomado
    if (!RunTest(0x34000040U, 1, 0x1000)) return 2;
    std::cout << "CBZ W32 no tomado: OK\n";

    // CBNZ W1, -4: tomado
    if (!RunTest(0x35FFFFE1U, 1, 0x0FFC)) return 3;
    std::cout << "CBNZ W32 tomado: OK\n";

    // CBNZ W1, -4: no tomado
    if (!RunTest(0x35FFFFE1U, 0, 0x1000)) return 4;
    std::cout << "CBNZ W32 no tomado: OK\n";

    // CBZ X2, +8
    if (!RunTest(0xB4000042U, 0, 0x1008)) return 5;
    std::cout << "CBZ X64: OK\n";

    // CBNZ X3, -4
    if (!RunTest(0xB5FFFFE3U, 1, 0x0FFC)) return 6;
    std::cout << "CBNZ X64: OK\n";

    // CBZ XZR, +8: XZR siempre vale cero
    if (!RunTest(0xB400005FU, 123, 0x1008)) return 7;
    std::cout << "CBZ XZR: OK\n";

    // CBNZ WZR, -4: WZR siempre vale cero
    if (!RunTest(0x35FFFFFFU, 123, 0x1000)) return 8;
    std::cout << "CBNZ WZR: OK\n";

    std::cout << "Preservacion de NZCV: OK\n";
    std::cout << "NEXORA CBZ/CBNZ: todas las pruebas superadas\n";

    return 0;
}
