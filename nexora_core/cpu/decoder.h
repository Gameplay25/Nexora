#pragma once

#include <cstdint>

namespace Nexora::CPU {

enum class InstructionType : std::uint8_t {
    Unknown,
    AddSubImmediate,
    AddSubShiftedRegister,
    LogicalShiftedRegister,
    BranchConditional,
    BranchImmediate,
    BranchCompareZero,
    BranchTestBit,
    BranchRegister,
    BranchLinkRegister,
    ReturnRegister,
    AddressGeneration,
    MoveWideImmediate,
    LoadStoreUnsignedImmediate, LoadStoreImmediate, LoadStoreUnscaledImmediate
};

enum class ShiftType : std::uint8_t {
    LSL = 0,
    LSR = 1,
    ASR = 2,
    ROR = 3
};

struct DecodedInstruction {
    InstructionType type = InstructionType::Unknown;
    std::uint32_t raw = 0;

    std::uint8_t rd = 0;
    std::uint8_t rn = 0;
    std::uint8_t rm = 0;

    std::uint16_t immediate = 0;
    std::uint8_t move_wide_operation = 0;
    std::uint8_t memory_size = 0;
    std::int16_t memory_offset = 0;
    std::uint8_t memory_address_mode = 0;
    std::uint8_t shift_amount = 0;
    ShiftType shift = ShiftType::LSL;

    std::uint8_t logical_operation = 0;
    std::uint8_t condition = 0;
    std::int32_t branch_offset = 0;
    std::int64_t address_offset = 0;

    bool is_64_bit = false;
    bool subtract = false;
    bool set_flags = false;
    bool invert = false;
    bool move_alias = false;
    bool branch_link = false;
    bool branch_nonzero = false;
    std::uint8_t bit_position = 0;
    bool page_relative = false;
    bool memory_load = false;

    bool IsValid() const {
        return type != InstructionType::Unknown;
    }
};

class ARM64Decoder {
public:
    static DecodedInstruction Decode(std::uint32_t instruction);
};

}
