#include "decoder.h"

namespace Nexora::CPU {

DecodedInstruction ARM64Decoder::Decode(
    std::uint32_t instruction
) {
    DecodedInstruction result{};
    result.raw = instruction;
    // BR / BLR / RET
    const std::uint32_t branch_register_opcode = instruction & 0xFFFFFC1FU;

    if (branch_register_opcode == 0xD61F0000U ||
        branch_register_opcode == 0xD63F0000U ||
        branch_register_opcode == 0xD65F0000U) {
        result.rn = static_cast<std::uint8_t>((instruction >> 5) & 0x1FU);


        if (branch_register_opcode == 0xD61F0000U) {
            result.type = InstructionType::BranchRegister;
        } else if (branch_register_opcode == 0xD63F0000U) {
            result.type = InstructionType::BranchLinkRegister;
        } else {
            result.type = InstructionType::ReturnRegister;
        }

        result.is_64_bit = true;
        return result;
    }


    // ADR / ADRP
    if ((instruction & 0x1F000000U) == 0x10000000U) {
        result.type = InstructionType::AddressGeneration;
        result.rd = static_cast<std::uint8_t>(instruction & 0x1FU);
        result.page_relative = ((instruction >> 31) & 1U) != 0;

        std::uint32_t immediate =
            (((instruction >> 5) & 0x7FFFFU) << 2) |
            ((instruction >> 29) & 0x3U);

        std::int64_t signed_immediate = immediate;
        if (immediate & 0x100000U) {
            signed_immediate |= ~0x1FFFFFLL;
        }

        result.address_offset = result.page_relative
            ? signed_immediate * 4096
            : signed_immediate;

        result.is_64_bit = true;
        return result;
    }

    // TBZ / TBNZ
    if ((instruction & 0x7E000000U) == 0x36000000U) {
        result.type = InstructionType::BranchTestBit;
        result.branch_nonzero = ((instruction >> 24) & 1U) != 0;
        result.rd = instruction & 0x1FU;

        result.bit_position = static_cast<std::uint8_t>(
            (((instruction >> 31) & 1U) << 5) |
            ((instruction >> 19) & 0x1FU)
        );

        const std::uint32_t immediate = (instruction >> 5) & 0x3FFFU;
        std::int32_t signed_immediate = static_cast<std::int32_t>(immediate);

        if (signed_immediate & 0x2000) {
            signed_immediate |= ~0x3FFF;
        }

        result.branch_offset = signed_immediate * 4;
        result.is_64_bit = ((instruction >> 31) & 1U) != 0;
        return result;
    }

    // CBZ / CBNZ
    if ((instruction & 0x7E000000U) == 0x34000000U) {
        result.type = InstructionType::BranchCompareZero;
        result.is_64_bit = ((instruction >> 31) & 1U) != 0;
        result.branch_nonzero = ((instruction >> 24) & 1U) != 0;
        result.rd = instruction & 0x1FU;

        std::int32_t immediate =
            static_cast<std::int32_t>((instruction >> 5) & 0x7FFFFU);

        if (immediate & 0x40000) {
            immediate |= ~0x7FFFF;
        }

        result.branch_offset = immediate * 4;
        return result;
    }

    // B.cond
    if ((instruction & 0xFF000010U) == 0x54000000U) {
        result.type = InstructionType::BranchConditional;

        std::int32_t immediate =
            static_cast<std::int32_t>((instruction >> 5) & 0x7FFFFU);

        if (immediate & 0x40000) {
            immediate |= ~0x7FFFF;
        }

        result.branch_offset = immediate * 4;
        result.condition = instruction & 0xF;

        return result;
    }

    // B / BL
    if ((instruction & 0x7C000000U) == 0x14000000U) {
        result.type = InstructionType::BranchImmediate;
        result.branch_link = ((instruction >> 31) & 1U) != 0;

        std::int32_t immediate =
            static_cast<std::int32_t>(instruction & 0x03FFFFFFU);

        if (immediate & 0x02000000) {
            immediate |= ~0x03FFFFFF;
        }

        result.branch_offset = immediate * 4;

        return result;
    }

    // ADD/SUB immediate
    if ((instruction & 0x1F000000U) == 0x11000000U) {
        result.type = InstructionType::AddSubImmediate;

        result.is_64_bit = (instruction >> 31) & 1;
        result.subtract = (instruction >> 30) & 1;
        result.set_flags = (instruction >> 29) & 1;

        result.rd = instruction & 0x1F;
        result.rn = (instruction >> 5) & 0x1F;

        result.immediate = static_cast<std::uint16_t>(
            (instruction >> 10) & 0xFFF
        );

        result.shift = ShiftType::LSL;
        result.shift_amount =
            ((instruction >> 22) & 1) ? 12 : 0;

        return result;
    }

    // ADD/SUB shifted register
    if ((instruction & 0x1F200000U) == 0x0B000000U) {
        result.type = InstructionType::AddSubShiftedRegister;

        result.is_64_bit = (instruction >> 31) & 1;
        result.subtract = (instruction >> 30) & 1;
        result.set_flags = (instruction >> 29) & 1;

        result.shift = static_cast<ShiftType>(
            (instruction >> 22) & 3
        );

        result.rm = (instruction >> 16) & 0x1F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
        result.shift_amount = (instruction >> 10) & 0x3F;

        if (!result.is_64_bit && result.shift_amount > 31) {
            return DecodedInstruction{};
        }

        if (result.shift == ShiftType::ROR) {
            return DecodedInstruction{};
        }

        return result;
    }

    // MOVN / MOVZ / MOVK (Move wide immediate)
    if ((instruction & 0x1F800000U) == 0x12800000U) {
        const std::uint8_t operation = static_cast<std::uint8_t>((instruction >> 29) & 0x3U);
        const bool is_64_bit = ((instruction >> 31) & 1U) != 0;
        const std::uint8_t hw = static_cast<std::uint8_t>((instruction >> 21) & 0x3U);

        if (operation == 1 || (!is_64_bit && hw > 1)) {
            return DecodedInstruction{};
        }

        result.type = InstructionType::MoveWideImmediate;
        result.is_64_bit = is_64_bit;
        result.move_wide_operation = operation;
        result.shift_amount = static_cast<std::uint8_t>(hw * 16);
        result.immediate = static_cast<std::uint16_t>((instruction >> 5) & 0xFFFFU);
        result.rd = static_cast<std::uint8_t>(instruction & 0x1FU);
        return result;
    }

    // Integer load/store unsigned immediate.
    if ((instruction & 0x3B000000U) == 0x39000000U &&
        (instruction & 0x04000000U) == 0) {
        const std::uint8_t size = static_cast<std::uint8_t>((instruction >> 30) & 3U);
        const std::uint8_t operation = static_cast<std::uint8_t>((instruction >> 22) & 3U);
        if (operation > 1) return DecodedInstruction{};
        result.type = InstructionType::LoadStoreUnsignedImmediate;
        result.memory_size = static_cast<std::uint8_t>(1U << size);
        result.memory_load = operation == 1;
        result.immediate = static_cast<std::uint16_t>((instruction >> 10) & 0xFFFU);
        result.rn = static_cast<std::uint8_t>((instruction >> 5) & 0x1FU);
        result.rd = static_cast<std::uint8_t>(instruction & 0x1FU);
        result.is_64_bit = size == 3;
        return result;
    }

    // Integer load/store: unscaled, pre-indexed and post-indexed.
    if ((instruction & 0x3B200000U) == 0x38000000U &&
        (instruction & 0x04000000U) == 0) {
        const std::uint8_t mode = static_cast<std::uint8_t>((instruction >> 10) & 3U);
        const std::uint8_t size = static_cast<std::uint8_t>((instruction >> 30) & 3U);
        const std::uint8_t operation = static_cast<std::uint8_t>((instruction >> 22) & 3U);

        if ((mode != 0 && mode != 1 && mode != 3) || operation > 1) {
            return DecodedInstruction{};
        }

        const std::uint8_t rn = static_cast<std::uint8_t>((instruction >> 5) & 0x1FU);
        const std::uint8_t rt = static_cast<std::uint8_t>(instruction & 0x1FU);
        const bool load = operation == 1;

        if (mode != 0 && rn == rt && rn != 31) {
            return DecodedInstruction{};
        }

        std::int16_t offset = static_cast<std::int16_t>((instruction >> 12) & 0x1FFU);
        if (offset & 0x100) {
            offset = static_cast<std::int16_t>(offset - 0x200);
        }

        result.type = mode == 0
            ? InstructionType::LoadStoreUnscaledImmediate
            : InstructionType::LoadStoreImmediate;
        result.memory_size = static_cast<std::uint8_t>(1U << size);
        result.memory_load = load;
        result.memory_offset = offset;
        result.memory_address_mode = mode;
        result.rn = rn;
        result.rd = rt;
        result.is_64_bit = size == 3;
        return result;
    }
    // Logical shifted register
    if ((instruction & 0x1F000000U) == 0x0A000000U) {
        result.type = InstructionType::LogicalShiftedRegister;

        result.is_64_bit = (instruction >> 31) & 1;
        result.logical_operation = (instruction >> 29) & 3;
        result.invert = (instruction >> 21) & 1;

        result.shift = static_cast<ShiftType>(
            (instruction >> 22) & 3
        );

        result.rm = (instruction >> 16) & 0x1F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;
        result.shift_amount = (instruction >> 10) & 0x3F;

        if (!result.is_64_bit && result.shift_amount > 31) {
            return DecodedInstruction{};
        }

        result.move_alias =
            result.logical_operation == 1 &&
            !result.invert &&
            result.rn == 31 &&
            result.shift == ShiftType::LSL &&
            result.shift_amount == 0;

        return result;
    }

    return result;
}

}
