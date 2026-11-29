#include <cstdint>
#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

bool CheckDecode(
    std::uint32_t opcode,
    InstructionType expected_type,
    std::uint8_t expected_rn
) {
    const auto instruction = ARM64Decoder::Decode(opcode);

    if (!instruction.IsValid() ||
        instruction.type != expected_type ||
        instruction.rn != expected_rn) {
        std::cerr << "Decodificacion incorrecta: 0x"
                  << std::hex << opcode << std::dec << "\n";
        return false;
    }

    return true;
}

bool CheckExecution(
    std::uint32_t opcode,
    InstructionType expected_type,
    std::uint64_t target,
    std::uint64_t expected_pc,
    std::uint64_t expected_x30,
    bool check_x30
) {
    CPUState state;

    const ProcessorFlags initial_flags{true, false, true, false};

    state.SetProgramCounter(0x1000);
    state.SetStackPointer(0xABCDEF00);
    state.WriteX(0, target);
    state.WriteX(17, target);
    state.WriteX(30, target);
    state.SetFlags(initial_flags);

    const auto instruction = ARM64Decoder::Decode(opcode);

    if (!instruction.IsValid() ||
        instruction.type != expected_type) {
        std::cerr << "Tipo de instruccion incorrecto\n";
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

    if (check_x30 && state.ReadX(30) != expected_x30) {
        std::cerr << "X30 incorrecto\n";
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
    if (!CheckDecode(0xD61F0000U, InstructionType::BranchRegister, 0))
        return 1;
    if (!CheckDecode(0xD61F0220U, InstructionType::BranchRegister, 17))
        return 2;
    if (!CheckDecode(0xD61F03C0U, InstructionType::BranchRegister, 30))
        return 3;
    if (!CheckDecode(0xD61F03E0U, InstructionType::BranchRegister, 31))
        return 4;

    std::cout << "Decoder BR: OK\n";

    if (!CheckDecode(0xD63F0000U, InstructionType::BranchLinkRegister, 0))
        return 5;
    if (!CheckDecode(0xD63F03C0U, InstructionType::BranchLinkRegister, 30))
        return 6;

    std::cout << "Decoder BLR: OK\n";

    if (!CheckDecode(0xD65F0000U, InstructionType::ReturnRegister, 0))
        return 7;
    if (!CheckDecode(0xD65F03C0U, InstructionType::ReturnRegister, 30))
        return 8;
    if (!CheckDecode(0xD65F03E0U, InstructionType::ReturnRegister, 31))
        return 9;

    std::cout << "Decoder RET: OK\n";

    if (ARM64Decoder::Decode(0xD61F0001U).IsValid() ||
        ARM64Decoder::Decode(0xD61F0400U).IsValid()) {
        std::cerr << "Se acepto una codificacion invalida\n";
        return 10;
    }

    std::cout << "Rechazo de codificaciones invalidas: OK\n";

    if (!CheckExecution(
        0xD61F0000U, InstructionType::BranchRegister,
        0x12345678, 0x12345678, 0x12345678, true
    )) return 11;

    std::cout << "BR X0: OK\n";

    if (!CheckExecution(
        0xD63F0220U, InstructionType::BranchLinkRegister,
        0x87654320, 0x87654320, 0x1004, true
    )) return 12;

    std::cout << "BLR X17 y enlace X30: OK\n";

    if (!CheckExecution(
        0xD63F03C0U, InstructionType::BranchLinkRegister,
        0x12345678, 0x12345678, 0x1004, true
    )) return 13;

    std::cout << "BLR X30 conserva destino original: OK\n";

    if (!CheckExecution(
        0xD65F03C0U, InstructionType::ReturnRegister,
        0xCAFEBABE, 0xCAFEBABE, 0xCAFEBABE, true
    )) return 14;

    std::cout << "RET X30: OK\n";

    if (!CheckExecution(
        0xD61F03E0U, InstructionType::BranchRegister,
        0x12345678, 0, 0x12345678, true
    )) return 15;

    std::cout << "BR XZR y lectura independiente de SP: OK\n";

    if (!CheckExecution(
        0xD65F03E0U, InstructionType::ReturnRegister,
        0x12345678, 0, 0x12345678, true
    )) return 16;

    std::cout << "RET XZR: OK\n";
    std::cout << "Preservacion de NZCV: OK\n";
    std::cout << "NEXORA BR/BLR/RET: todas las pruebas superadas\n";

    return 0;
}
