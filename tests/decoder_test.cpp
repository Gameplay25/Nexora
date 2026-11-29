#include <iostream>
#include <cstdint>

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

    // LDR X0, [X1, #-8]! (pre-indexed)
    auto encode_indexed = [](unsigned size, unsigned operation, int offset,
                             unsigned mode, unsigned rn, unsigned rt) {
        return static_cast<std::uint32_t>(
            0x38000000U | (size << 30) | (operation << 22) |
            ((static_cast<unsigned>(offset) & 0x1FFU) << 12) |
            (mode << 10) | (rn << 5) | rt);
    };

    auto pre_load = ARM64Decoder::Decode(
        encode_indexed(3, 1, -8, 3, 1, 0));
    if (!pre_load.IsValid() ||
        pre_load.type != InstructionType::LoadStoreImmediate) return 31;
    if (pre_load.memory_size != 8 ||
        !pre_load.memory_load ||
        pre_load.memory_offset != -8) return 32;
    if (pre_load.memory_address_mode != 3 ||
        pre_load.rn != 1 || pre_load.rd != 0) return 33;
    std::cout << "Decodificacion LDR pre-indexado: OK\n";

    // STR W3, [X2], #12 (post-indexed)
    auto post_store = ARM64Decoder::Decode(
        encode_indexed(2, 0, 12, 1, 2, 3));
    if (!post_store.IsValid() ||
        post_store.type != InstructionType::LoadStoreImmediate) return 34;
    if (post_store.memory_size != 4 ||
        post_store.memory_load ||
        post_store.memory_offset != 12) return 35;
    if (post_store.memory_address_mode != 1 ||
        post_store.rn != 2 || post_store.rd != 3) return 36;
    std::cout << "Decodificacion STR post-indexado: OK\n";

    auto min_offset = ARM64Decoder::Decode(
        encode_indexed(0, 1, -256, 3, 4, 5));
    if (!min_offset.IsValid() || min_offset.memory_offset != -256) return 37;

    auto max_offset = ARM64Decoder::Decode(
        encode_indexed(1, 1, 255, 1, 4, 5));
    if (!max_offset.IsValid() || max_offset.memory_offset != 255) return 38;
    std::cout << "Limites del inmediato con signo: OK\n";

    if (ARM64Decoder::Decode(encode_indexed(3, 1, 0, 0, 1, 0)).type != InstructionType::LoadStoreUnscaledImmediate) return 39;
    if (ARM64Decoder::Decode(encode_indexed(3, 2, 0, 3, 1, 0)).IsValid()) return 40;
    if (ARM64Decoder::Decode(
        encode_indexed(3, 1, 0, 3, 1, 0) | 0x04000000U).IsValid()) return 41;
    std::cout << "Rechazo de modos y operaciones no soportados: OK\n";
    // LDUR X0, [X1, #-8]
    auto unscaled_load = ARM64Decoder::Decode(
        encode_indexed(3, 1, -8, 0, 1, 0));
    if (!unscaled_load.IsValid() ||
        unscaled_load.type != InstructionType::LoadStoreUnscaledImmediate) return 42;
    if (unscaled_load.memory_size != 8 ||
        !unscaled_load.memory_load ||
        unscaled_load.memory_offset != -8 ||
        unscaled_load.memory_address_mode != 0) return 43;
    if (unscaled_load.rn != 1 || unscaled_load.rd != 0) return 44;

    // STUR W3, [X2, #12]
    auto unscaled_store = ARM64Decoder::Decode(
        encode_indexed(2, 0, 12, 0, 2, 3));
    if (!unscaled_store.IsValid() ||
        unscaled_store.type != InstructionType::LoadStoreUnscaledImmediate) return 45;
    if (unscaled_store.memory_size != 4 ||
        unscaled_store.memory_load ||
        unscaled_store.memory_offset != 12) return 46;

    auto unscaled_min = ARM64Decoder::Decode(
        encode_indexed(0, 1, -256, 0, 4, 5));
    auto unscaled_max = ARM64Decoder::Decode(
        encode_indexed(1, 1, 255, 0, 4, 5));
    if (!unscaled_min.IsValid() || unscaled_min.memory_offset != -256) return 47;
    if (!unscaled_max.IsValid() || unscaled_max.memory_offset != 255) return 48;

    // Unscaled mode must allow Rn == Rt.
    auto unscaled_overlap = ARM64Decoder::Decode(
        encode_indexed(3, 0, 0, 0, 1, 1));
    if (!unscaled_overlap.IsValid()) return 49;

    // Unprivileged mode and unsupported operation remain rejected.
    if (ARM64Decoder::Decode(
        encode_indexed(3, 1, 0, 2, 1, 0)).IsValid()) return 50;
    if (ARM64Decoder::Decode(
        encode_indexed(3, 2, 0, 0, 1, 0)).IsValid()) return 51;

    std::cout << "LDUR/STUR: decodificacion y offset sin escalado: OK\n";
    std::cout << "LDUR/STUR: limites, solapamiento y modos invalidos: OK\n";
    auto invalid = ARM64Decoder::Decode(0xFFFFFFFFU);

    if (invalid.IsValid()) return 30;

    std::cout << "Rechazo de instruccion desconocida: OK\n";
    std::cout << "NEXORA ARM64 DECODER: todas las pruebas superadas\n";

    return 0;
}
