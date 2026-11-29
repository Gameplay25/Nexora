#include "interpreter.h"

#include <limits>
#include <cstdint>

namespace Nexora::CPU {

namespace {

std::uint64_t WidthMask(bool is_64_bit) {
    return is_64_bit ? UINT64_MAX : UINT32_MAX;
}

std::uint64_t ReadRegister(
    const CPUState& state,
    std::uint8_t index,
    bool is_64_bit,
    bool register_31_is_sp
) {
    if (index == 31) {
        return register_31_is_sp
            ? state.StackPointer() & WidthMask(is_64_bit)
            : 0;
    }

    return is_64_bit ? state.ReadX(index) : state.ReadW(index);
}

void WriteRegister(
    CPUState& state,
    std::uint8_t index,
    std::uint64_t value,
    bool is_64_bit,
    bool register_31_is_sp
) {
    value &= WidthMask(is_64_bit);

    if (index == 31) {
        if (register_31_is_sp) {
            state.SetStackPointer(value);
        }
        return;
    }

    if (is_64_bit) {
        state.WriteX(index, value);
    } else {
        state.WriteW(index, static_cast<std::uint32_t>(value));
    }
}

std::uint64_t ApplyShift(
    std::uint64_t value,
    ShiftType shift,
    std::uint8_t amount,
    bool is_64_bit
) {
    const unsigned bits = is_64_bit ? 64 : 32;
    const std::uint64_t mask = WidthMask(is_64_bit);

    value &= mask;

    if (amount == 0) {
        return value;
    }

    switch (shift) {
        case ShiftType::LSL:
            return (value << amount) & mask;

        case ShiftType::LSR:
            return value >> amount;

        case ShiftType::ASR:
            if (is_64_bit) {
                return static_cast<std::uint64_t>(
                    static_cast<std::int64_t>(value) >> amount
                );
            }

            return static_cast<std::uint32_t>(
                static_cast<std::int32_t>(
                    static_cast<std::uint32_t>(value)
                ) >> amount
            );

        case ShiftType::ROR:
            if (is_64_bit) {
                return (value >> amount) |
                    (value << (bits - amount));
            }

            return static_cast<std::uint32_t>(
                (value >> amount) |
                (value << (bits - amount))
            );
    }

    return 0;
}

void UpdateArithmeticFlags(
    CPUState& state,
    std::uint64_t lhs,
    std::uint64_t rhs,
    std::uint64_t result,
    bool is_64_bit,
    bool subtract
) {
    const unsigned bits = is_64_bit ? 64 : 32;
    const std::uint64_t sign_bit = 1ULL << (bits - 1);
    const std::uint64_t mask = WidthMask(is_64_bit);

    lhs &= mask;
    rhs &= mask;
    result &= mask;

    ProcessorFlags flags{};
    flags.zero = result == 0;
    flags.negative = (result & sign_bit) != 0;

    if (subtract) {
        flags.carry = lhs >= rhs;
        flags.overflow =
            ((lhs ^ rhs) & (lhs ^ result) & sign_bit) != 0;
    } else {
        if (is_64_bit) {
            flags.carry = result < lhs;
        } else {
            flags.carry = (lhs + rhs) > UINT32_MAX;
        }

        flags.overflow =
            ((~(lhs ^ rhs)) & (lhs ^ result) & sign_bit) != 0;
    }

    state.SetFlags(flags);
}

void UpdateLogicalFlags(
    CPUState& state,
    std::uint64_t result,
    bool is_64_bit
) {
    const std::uint64_t sign_bit =
        is_64_bit ? (1ULL << 63) : (1ULL << 31);

    ProcessorFlags flags{};
    flags.negative = (result & sign_bit) != 0;
    flags.zero = (result & WidthMask(is_64_bit)) == 0;
    flags.carry = false;
    flags.overflow = false;

    state.SetFlags(flags);
}

bool ConditionPassed(
    const ProcessorFlags& flags,
    std::uint8_t condition
) {
    switch (condition) {
        case 0:  return flags.zero;                         // EQ
        case 1:  return !flags.zero;                        // NE
        case 2:  return flags.carry;                        // CS
        case 3:  return !flags.carry;                       // CC
        case 4:  return flags.negative;                     // MI
        case 5:  return !flags.negative;                    // PL
        case 6:  return flags.overflow;                     // VS
        case 7:  return !flags.overflow;                    // VC
        case 8:  return flags.carry && !flags.zero;         // HI
        case 9:  return !flags.carry || flags.zero;         // LS
        case 10: return flags.negative == flags.overflow;   // GE
        case 11: return flags.negative != flags.overflow;   // LT
        case 12: return !flags.zero &&
                        flags.negative == flags.overflow;  // GT
        case 13: return flags.zero ||
                        flags.negative != flags.overflow;  // LE
        case 14: return true;                               // AL
        case 15: return true;                              // NV en AArch64
        default: return false;                              // NV/reserved
    }
}

}

bool ARM64Interpreter::Execute(
    CPUState& state,
    const DecodedInstruction& instruction
) {
    if (!instruction.IsValid()) {
        return false;
    }

    if (instruction.type == InstructionType::BranchTestBit) {
        const std::uint64_t value = ReadRegister(
            state, instruction.rd, instruction.is_64_bit, false
        );

        const bool bit_is_set =
            ((value >> instruction.bit_position) & 1ULL) != 0;

        const bool should_branch =
            instruction.branch_nonzero ? bit_is_set : !bit_is_set;

        if (should_branch) {
            state.SetProgramCounter(
                state.ProgramCounter() +
                static_cast<std::uint64_t>(
                    static_cast<std::int64_t>(instruction.branch_offset)
                )
            );
        }

        return true;
    }

    if (instruction.type == InstructionType::BranchCompareZero) {
        const std::uint64_t value = ReadRegister(
            state, instruction.rd, instruction.is_64_bit, false
        );

        const bool is_zero = value == 0;
        const bool should_branch =
            instruction.branch_nonzero ? !is_zero : is_zero;

        if (should_branch) {
            state.SetProgramCounter(
                state.ProgramCounter() +
                static_cast<std::uint64_t>(
                    static_cast<std::int64_t>(instruction.branch_offset)
                )
            );
        }

        return true;
    }

    if (instruction.type == InstructionType::BranchConditional) {
        if (instruction.condition > 15) {
            return false;
        }

        if (ConditionPassed(state.Flags(), instruction.condition)) {
            state.SetProgramCounter(
                state.ProgramCounter() +
                static_cast<std::uint64_t>(
                    static_cast<std::int64_t>(instruction.branch_offset)
                )
            );
        }

        return true;
    }

    if (instruction.type == InstructionType::BranchImmediate) {
        const std::uint64_t current_pc = state.ProgramCounter();

        if (instruction.branch_link) {
            state.WriteX(30, current_pc + 4);
        }

        state.SetProgramCounter(
            current_pc + static_cast<std::uint64_t>(
                static_cast<std::int64_t>(instruction.branch_offset)
            )
        );

        return true;
    }

    if (instruction.type == InstructionType::BranchRegister ||
        instruction.type == InstructionType::BranchLinkRegister ||
        instruction.type == InstructionType::ReturnRegister) {
        const std::uint64_t target = ReadRegister(
            state, instruction.rn, true, false
        );

        if (instruction.type == InstructionType::BranchLinkRegister) {
            state.WriteX(30, state.ProgramCounter() + 4);
        }

        state.SetProgramCounter(target);
        return true;
    }

    if (instruction.type == InstructionType::AddressGeneration) {
        const std::uint64_t pc = state.ProgramCounter();
        const std::uint64_t base = instruction.page_relative
            ? (pc & ~std::uint64_t{0xFFF})
            : pc;

        const std::uint64_t address = base +
            static_cast<std::uint64_t>(instruction.address_offset);

        WriteRegister(state, instruction.rd, address, true, false);
        return true;
    }

    const bool is_64_bit = instruction.is_64_bit;
    const std::uint64_t mask = WidthMask(is_64_bit);

    switch (instruction.type) {
        case InstructionType::AddSubImmediate: {
            const std::uint64_t lhs = ReadRegister(
                state, instruction.rn, is_64_bit, true
            );

            const std::uint64_t rhs =
                static_cast<std::uint64_t>(instruction.immediate)
                << instruction.shift_amount;

            const std::uint64_t result = instruction.subtract
                ? (lhs - rhs) & mask
                : (lhs + rhs) & mask;

            if (instruction.set_flags) {
                UpdateArithmeticFlags(
                    state, lhs, rhs, result,
                    is_64_bit, instruction.subtract
                );
            }

            WriteRegister(
                state,
                instruction.rd,
                result,
                is_64_bit,
                !instruction.set_flags
            );

            return true;
        }

        case InstructionType::AddSubShiftedRegister: {
            const std::uint64_t lhs = ReadRegister(
                state, instruction.rn, is_64_bit, false
            );

            const std::uint64_t source = ReadRegister(
                state, instruction.rm, is_64_bit, false
            );

            const std::uint64_t rhs = ApplyShift(
                source,
                instruction.shift,
                instruction.shift_amount,
                is_64_bit
            ) & mask;

            const std::uint64_t result = instruction.subtract
                ? (lhs - rhs) & mask
                : (lhs + rhs) & mask;

            if (instruction.set_flags) {
                UpdateArithmeticFlags(
                    state, lhs, rhs, result,
                    is_64_bit, instruction.subtract
                );
            }

            WriteRegister(
                state, instruction.rd, result,
                is_64_bit, false
            );

            return true;
        }

        case InstructionType::MoveWideImmediate: {
            const std::uint64_t immediate =
                static_cast<std::uint64_t>(instruction.immediate)
                << instruction.shift_amount;

            std::uint64_t result = 0;

            switch (instruction.move_wide_operation) {
                case 0: // MOVN
                    result = (~immediate) & mask;
                    break;

                case 2: // MOVZ
                    result = immediate & mask;
                    break;

                case 3: { // MOVK
                    const std::uint64_t old_value = ReadRegister(
                        state, instruction.rd, is_64_bit, false
                    );
                    const std::uint64_t field_mask =
                        std::uint64_t{0xFFFF} << instruction.shift_amount;
                    result = (old_value & ~field_mask) | immediate;
                    result &= mask;
                    break;
                }

                default:
                    return false;
            }

            WriteRegister(
                state, instruction.rd, result, is_64_bit, false
            );
            return true;
        }

        case InstructionType::LogicalShiftedRegister: {
            const std::uint64_t lhs = ReadRegister(
                state, instruction.rn, is_64_bit, false
            );

            std::uint64_t rhs = ReadRegister(
                state, instruction.rm, is_64_bit, false
            );

            rhs = ApplyShift(
                rhs,
                instruction.shift,
                instruction.shift_amount,
                is_64_bit
            );

            if (instruction.invert) {
                rhs = (~rhs) & mask;
            }

            std::uint64_t result = 0;

            switch (instruction.logical_operation) {
                case 0:
                    result = lhs & rhs;
                    break;

                case 1:
                    result = lhs | rhs;
                    break;

                case 2:
                    result = lhs ^ rhs;
                    break;

                case 3:
                    result = lhs & rhs;
                    break;

                default:
                    return false;
            }

            result &= mask;

            if (instruction.logical_operation == 3) {
                UpdateLogicalFlags(state, result, is_64_bit);
            }

            WriteRegister(
                state,
                instruction.rd,
                result,
                is_64_bit,
                false
            );

            return true;
        }

        default:
            return false;
    }
}


bool ARM64Interpreter::Execute(
    CPUState& state,
    const DecodedInstruction& instruction,
    Memory::MemoryManager& memory
) {
    if (!instruction.IsValid()) {
        return false;
    }

    const bool unsigned_offset =
        instruction.type == InstructionType::LoadStoreUnsignedImmediate;
    const bool indexed =
        instruction.type == InstructionType::LoadStoreImmediate;
    const bool unscaled =
        instruction.type == InstructionType::LoadStoreUnscaledImmediate;

    if (!unsigned_offset && !indexed && !unscaled) {
        return Execute(state, instruction);
    }

    const std::uint8_t size = instruction.memory_size;
    if (size != 1 && size != 2 && size != 4 && size != 8) {
        return false;
    }

    const std::uint64_t base = ReadRegister(
        state, instruction.rn, true, true
    );

    std::uint64_t address = base;
    std::uint64_t updated_base = base;
    bool writeback = false;

    if (unsigned_offset) {
        const std::uint64_t offset =
            static_cast<std::uint64_t>(instruction.immediate) * size;

        if (offset > std::numeric_limits<std::uint64_t>::max() - base) {
            return false;
        }

        address = base + offset;
    } else {
        if (unscaled) {
            if (instruction.memory_address_mode != 0) {
                return false;
            }
        } else {
            if (instruction.memory_address_mode != 1 &&
                instruction.memory_address_mode != 3) {
                return false;
            }

            if (instruction.rn == instruction.rd &&
                instruction.rn != 31) {
                return false;
            }
        }

        const std::int64_t signed_offset = instruction.memory_offset;
        std::uint64_t adjusted = base;

        if (signed_offset >= 0) {
            const std::uint64_t delta =
                static_cast<std::uint64_t>(signed_offset);

            if (delta > std::numeric_limits<std::uint64_t>::max() - base) {
                return false;
            }

            adjusted = base + delta;
        } else {
            const std::uint64_t delta =
                static_cast<std::uint64_t>(-signed_offset);

            if (delta > base) {
                return false;
            }

            adjusted = base - delta;
        }

        if (unscaled) {
            address = adjusted;
        } else {
            updated_base = adjusted;
            writeback = true;

            // Mode 3: pre-index. Mode 1: post-index.
            if (instruction.memory_address_mode == 3) {
                address = adjusted;
            }
        }
    }

    if (instruction.memory_load) {
        std::uint64_t value = 0;
        bool success = false;

        switch (size) {
            case 1: {
                std::uint8_t temporary = 0;
                success = memory.Read8(address, temporary);
                value = temporary;
                break;
            }
            case 2: {
                std::uint16_t temporary = 0;
                success = memory.Read16(address, temporary);
                value = temporary;
                break;
            }
            case 4: {
                std::uint32_t temporary = 0;
                success = memory.Read32(address, temporary);
                value = temporary;
                break;
            }
            case 8:
                success = memory.Read64(address, value);
                break;
            default:
                return false;
        }

        if (!success) {
            return false;
        }

        WriteRegister(state, instruction.rd, value, size == 8, false);

        if (writeback) {
            WriteRegister(state, instruction.rn, updated_base, true, true);
        }

        return true;
    }

    const std::uint64_t value = ReadRegister(
        state, instruction.rd, size == 8, false
    );

    bool success = false;

    switch (size) {
        case 1:
            success = memory.Write8(
                address, static_cast<std::uint8_t>(value)
            );
            break;
        case 2:
            success = memory.Write16(
                address, static_cast<std::uint16_t>(value)
            );
            break;
        case 4:
            success = memory.Write32(
                address, static_cast<std::uint32_t>(value)
            );
            break;
        case 8:
            success = memory.Write64(address, value);
            break;
        default:
            return false;
    }

    if (!success) {
        return false;
    }

    if (writeback) {
        WriteRegister(state, instruction.rn, updated_base, true, true);
    }

    return true;
}


}
