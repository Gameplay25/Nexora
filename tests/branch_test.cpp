#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

bool ExpectedCondition(
    const ProcessorFlags& f,
    unsigned c
) {
    switch (c) {
        case 0:  return f.zero;
        case 1:  return !f.zero;
        case 2:  return f.carry;
        case 3:  return !f.carry;
        case 4:  return f.negative;
        case 5:  return !f.negative;
        case 6:  return f.overflow;
        case 7:  return !f.overflow;
        case 8:  return f.carry && !f.zero;
        case 9:  return !f.carry || f.zero;
        case 10: return f.negative == f.overflow;
        case 11: return f.negative != f.overflow;
        case 12: return !f.zero &&
                        f.negative == f.overflow;
        case 13: return f.zero ||
                        f.negative != f.overflow;
        case 14:
        case 15: return true;
        default: return false;
    }
}

int main() {
    CPUState state;

    unsigned checks = 0;

    for (unsigned bits = 0; bits < 16; ++bits) {
        ProcessorFlags flags{
            (bits & 1) != 0,
            (bits & 2) != 0,
            (bits & 4) != 0,
            (bits & 8) != 0
        };

        for (unsigned condition = 0; condition < 16; ++condition) {
            state.SetFlags(flags);
            state.SetProgramCounter(0x1000);

            const std::uint32_t opcode =
                0x54000040U | condition;

            auto instruction = ARM64Decoder::Decode(opcode);

            if (!instruction.IsValid()) {
                std::cerr << "Fallo de decodificacion\n";
                return 1;
            }

            if (!ARM64Interpreter::Execute(state, instruction)) {
                std::cerr << "Fallo de ejecucion\n";
                return 2;
            }

            const bool expected =
                ExpectedCondition(flags, condition);

            const std::uint64_t expected_pc =
                expected ? 0x1008 : 0x1000;

            if (state.ProgramCounter() != expected_pc) {
                std::cerr
                    << "PC incorrecto. NZCV=" << bits
                    << " condicion=" << condition << "\n";
                return 3;
            }

            const auto actual_flags = state.Flags();

            if (actual_flags.negative != flags.negative ||
                actual_flags.zero != flags.zero ||
                actual_flags.carry != flags.carry ||
                actual_flags.overflow != flags.overflow) {
                std::cerr << "Las banderas NZCV fueron modificadas\n";
                return 4;
            }

            ++checks;
        }
    }

    std::cout << "Condiciones ARM64: 256 comprobaciones OK\n";
    std::cout << "PC en saltos tomados y no tomados: OK\n";
    std::cout << "Preservacion de banderas NZCV: OK\n";
    std::cout << "NEXORA BRANCH: todas las pruebas superadas\n";

    return 0;
}
