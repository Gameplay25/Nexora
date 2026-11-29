#include <iostream>

#include "cpu/decoder.h"

int main() {
    using namespace Nexora::CPU;

    // ADD X0, X1, #5
    auto add = ARM64Decoder::Decode(0x91001420U);

    if (!add.IsValid()) return 1;
    if (add.type != InstructionType::AddSubImmediate) return 2;
    if (!add.is_64_bit || add.subtract) return 3;
    if (add.rd != 0 || add.rn != 1) return 4;
    if (add.immediate != 5) return 5;

    std::cout << "Decodificacion ADD inmediato: OK\n";

    // SUB W2, W3, #7
    auto sub = ARM64Decoder::Decode(0x51001C62U);

    if (!sub.IsValid()) return 6;
    if (!sub.subtract || sub.is_64_bit) return 7;
    if (sub.rd != 2 || sub.rn != 3) return 8;
    if (sub.immediate != 7) return 9;

    std::cout << "Decodificacion SUB inmediato: OK\n";

    // ADD X4, X5, X6
    auto add_register = ARM64Decoder::Decode(0x8B0600A4U);

    if (!add_register.IsValid()) return 10;
    if (add_register.type != InstructionType::AddSubShiftedRegister) return 11;
    if (add_register.subtract) return 12;
    if (add_register.rd != 4 ||
        add_register.rn != 5 ||
        add_register.rm != 6) return 13;

    std::cout << "Decodificacion ADD entre registros: OK\n";

    // SUB X7, X8, X9
    auto sub_register = ARM64Decoder::Decode(0xCB090107U);

    if (!sub_register.IsValid()) return 14;
    if (!sub_register.subtract) return 15;
    if (sub_register.rd != 7 ||
        sub_register.rn != 8 ||
        sub_register.rm != 9) return 16;

    std::cout << "Decodificacion SUB entre registros: OK\n";

    // MOV X10, X11
    auto move = ARM64Decoder::Decode(0xAA0B03EAU);

    if (!move.IsValid()) return 17;
    if (move.type != InstructionType::LogicalShiftedRegister) return 18;
    if (!move.move_alias) return 19;
    if (move.rd != 10 || move.rm != 11) return 20;

    std::cout << "Deteccion del alias MOV: OK\n";

    // ADD con ROR reservado
    auto invalid_ror = ARM64Decoder::Decode(0x8BC600A4U);

    if (invalid_ror.IsValid()) return 21;

    std::cout << "Rechazo de ROR reservado en ADD: OK\n";

    // B.EQ +8
    auto branch_forward = ARM64Decoder::Decode(0x54000040U);

    if (!branch_forward.IsValid()) return 22;
    if (branch_forward.type != InstructionType::BranchConditional) return 23;
    if (branch_forward.branch_offset != 8) return 24;
    if (branch_forward.condition != 0) return 25;

    std::cout << "Decodificacion B.EQ hacia delante: OK\n";

    // B.NE -4
    auto branch_backward = ARM64Decoder::Decode(0x54FFFFE1U);

    if (!branch_backward.IsValid()) return 26;
    if (branch_backward.branch_offset != -4) return 27;
    if (branch_backward.condition != 1) return 28;

    std::cout << "Decodificacion B.NE hacia atras: OK\n";

    // Bit reservado de B.cond
    auto invalid_branch = ARM64Decoder::Decode(0x54000010U);

    if (invalid_branch.IsValid()) return 29;

    std::cout << "Rechazo de B.cond con bit reservado: OK\n";

    auto invalid = ARM64Decoder::Decode(0xFFFFFFFFU);

    if (invalid.IsValid()) return 30;

    std::cout << "Rechazo de instruccion desconocida: OK\n";
    std::cout << "NEXORA ARM64 DECODER: todas las pruebas superadas\n";

    return 0;
}
