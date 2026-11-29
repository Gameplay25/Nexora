#include <cstdint>
#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

bool RunBranchTest(
    std::uint32_t opcode,
    std::uint64_t initial_pc,
    std::uint64_t expected_pc,
    bool expected_link
) {
    CPUState state;

    constexpr std::uint64_t InitialLR = 0xDEADBEEF12345678ULL;

    const ProcessorFlags initial_flags{
        true, false, true, false
    };

    state.SetProgramCounter(initial_pc);
    state.WriteX(30, InitialLR);
    state.SetFlags(initial_flags);

    const auto instruction = ARM64Decoder::Decode(opcode);

    if (!instruction.IsValid()) {
        std::cerr << "Instruccion no decodificada\n";
        return false;
    }

    if (instruction.type != InstructionType::BranchImmediate) {
        std::cerr << "Tipo de instruccion incorrecto\n";
        return false;
    }

    if (instruction.branch_link != expected_link) {
        std::cerr << "Indicador de enlace incorrecto\n";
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

    const std::uint64_t expected_lr =
        expected_link ? initial_pc + 4 : InitialLR;

    if (state.ReadX(30) != expected_lr) {
        std::cerr << "Registro X30 incorrecto\n";
        return false;
    }

    const auto flags = state.Flags();

    if (flags.negative != initial_flags.negative ||
        flags.zero != initial_flags.zero ||
        flags.carry != initial_flags.carry ||
        flags.overflow != initial_flags.overflow) {
        std::cerr << "Las banderas NZCV fueron modificadas\n";
        return false;
    }

    return true;
}

int main() {
    if (!RunBranchTest(0x14000002U, 0x1000, 0x1008, false)) {
        return 1;
    }
    std::cout << "B hacia delante: OK\n";

    if (!RunBranchTest(0x17FFFFFFU, 0x1000, 0x0FFC, false)) {
        return 2;
    }
    std::cout << "B hacia atras: OK\n";

    if (!RunBranchTest(0x94000002U, 0x1000, 0x1008, true)) {
        return 3;
    }
    std::cout << "BL hacia delante y enlace X30: OK\n";

    if (!RunBranchTest(0x97FFFFFFU, 0x1000, 0x0FFC, true)) {
        return 4;
    }
    std::cout << "BL hacia atras y enlace X30: OK\n";

    std::cout << "Preservacion de NZCV: OK\n";
    std::cout << "NEXORA BRANCH IMMEDIATE: todas las pruebas superadas\n";

    return 0;
}
