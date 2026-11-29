#include "decoder.h"

namespace Nexora::CPU {

DecodedInstruction ARM64Decoder::Decode(
    std::uint32_t instruction
) {
    DecodedInstruction result{};
    result.raw = instruction;

    // ADD/SUB immediate
    if ((instruction & 0x1F000000U) == 0x11000000U) {
        result.type = InstructionType::AddSubImmediate;

        result.is_64_bit = (instruction >> 31) & 1;
        result.subtract = (instruction >> 30) & 1;
        result.set_flags = (instruction >> 29) & 1;

        result.rd = instruction & 0x1F;
        result.rn = (instruction >> 5) & 0x1F;

        result.immediate =
            static_cast<std::uint16_t>(
                (instruction >> 10) & 0xFFF
            );

        result.shift =
            ((instruction >> 22) & 1)
                ? ShiftType::LSL
                : ShiftType::LSL;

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

        result.shift =
            static_cast<ShiftType>((instruction >> 22) & 3);

        result.rm = (instruction >> 16) & 0x1F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;

        result.shift_amount =
            (instruction >> 10) & 0x3F;

        if (!result.is_64_bit && result.shift_amount > 31) {
            return DecodedInstruction{};
        }

        if (result.is_64_bit && result.shift_amount > 63) {
            return DecodedInstruction{};
        }

        return result;
    }

    // Logical shifted register
    if ((instruction & 0x1F000000U) == 0x0A000000U) {
        result.type = InstructionType::LogicalShiftedRegister;

        result.is_64_bit = (instruction >> 31) & 1;
        result.logical_operation =
            (instruction >> 29) & 3;

        result.invert = (instruction >> 21) & 1;

        result.shift =
            static_cast<ShiftType>((instruction >> 22) & 3);

        result.rm = (instruction >> 16) & 0x1F;
        result.rn = (instruction >> 5) & 0x1F;
        result.rd = instruction & 0x1F;

        result.shift_amount =
            (instruction >> 10) & 0x3F;

        if (!result.is_64_bit && result.shift_amount > 31) {
            return DecodedInstruction{};
        }

        if (result.is_64_bit && result.shift_amount > 63) {
            return DecodedInstruction{};
        }

        // MOV Xd, Xm is an alias of ORR Xd, XZR, Xm.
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
