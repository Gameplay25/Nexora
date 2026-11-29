#include <cstdint>
#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

bool RunTest(
    std::uint32_t opcode,
    std::uint64_t register_value,
    std::uint64_t expected_pc,
    std::uint8_t expected_bit,
    bool expected_64_bit,
    bool expected_nonzero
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
        instruction.type != InstructionType::BranchTestBit ||
        instruction.bit_position != expected_bit ||
        instruction.is_64_bit != expected_64_bit ||
        instruction.branch_nonzero != expected_nonzero) {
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
    if (!RunTest(0x36180040U, 0, 0x1008, 3, false, false)) return 1;
    std::cout << "TBZ W32 bit 3 tomado: OK\n";

    if (!RunTest(0x36180040U, 8, 0x1000, 3, false, false)) return 2;
    std::cout << "TBZ W32 bit 3 no tomado: OK\n";

    if (!RunTest(0x372FFFE1U, 1ULL << 5, 0x0FFC, 5, false, true)) return 3;
    std::cout << "TBNZ W32 bit 5 tomado: OK\n";

    if (!RunTest(0x36F80042U, 0, 0x1008, 31, false, false)) return 4;
    std::cout << "TBZ W32 bit 31: OK\n";

    if (!RunTest(0xB707FFE3U, 1ULL << 32, 0x0FFC, 32, true, true)) return 5;
    std::cout << "TBNZ X64 bit 32: OK\n";

    if (!RunTest(0xB7FFFFE3U, 1ULL << 63, 0x0FFC, 63, true, true)) return 6;
    std::cout << "TBNZ X64 bit 63: OK\n";

    if (!RunTest(0xB6F8005FU, 123, 0x1008, 63, true, false)) return 7;
    std::cout << "TBZ XZR bit 63: OK\n";

    if (!RunTest(0x37FFFFFFU, 123, 0x1000, 31, false, true)) return 8;
    std::cout << "TBNZ WZR bit 31: OK\n";

    std::cout << "Preservacion de NZCV: OK\n";
    std::cout << "NEXORA TBZ/TBNZ: todas las pruebas superadas\n";

    return 0;
}
