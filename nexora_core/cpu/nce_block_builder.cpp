#include "nce_block_builder.h"

#include <limits>

namespace Nexora::CPU {

bool NceBlockBuilder::EndsBlock(InstructionType type) {
    switch (type) {
        case InstructionType::BranchConditional:
        case InstructionType::BranchImmediate:
        case InstructionType::BranchCompareZero:
        case InstructionType::BranchTestBit:
        case InstructionType::BranchRegister:
        case InstructionType::BranchLinkRegister:
        case InstructionType::ReturnRegister:
            return true;

        default:
            return false;
    }
}

NceBlockBuildResult NceBlockBuilder::Build(
    const Memory::MemoryManager& memory,
    std::uint64_t guest_entry,
    std::size_t max_instructions
) {
    NceBlockBuildResult result{};

    if ((guest_entry & 3U) != 0 ||
        max_instructions == 0 ||
        max_instructions > NceMaximumBlockInstructions) {
        result.status = NceBlockBuildStatus::InvalidArgument;
        result.fallback_pc = guest_entry;
        return result;
    }

    result.block.guest_start = guest_entry;
    result.fallback_pc = guest_entry;
    result.block.instructions.reserve(max_instructions);

    std::uint64_t pc = guest_entry;

    for (std::size_t index = 0;
         index < max_instructions;
         ++index) {
        std::uint32_t raw_instruction = 0;

        if (!memory.Fetch32(pc, raw_instruction)) {
            result.status = NceBlockBuildStatus::FetchFault;
            result.fallback_pc = pc;
            result.block.fallthrough_pc = pc;
            return result;
        }

        DecodedInstruction decoded =
            ARM64Decoder::Decode(raw_instruction);

        if (!decoded.IsValid()) {
            result.status =
                NceBlockBuildStatus::UnsupportedInstruction;
            result.fallback_pc = pc;
            result.block.fallthrough_pc = pc;
            return result;
        }

        result.block.instructions.push_back({
            pc,
            decoded
        });

        if (EndsBlock(decoded.type)) {
            if (pc > std::numeric_limits<std::uint64_t>::max() - 4) {
                result.status = NceBlockBuildStatus::AddressOverflow;
                result.fallback_pc = pc;
                return result;
            }

            result.block.fallthrough_pc = pc + 4;
            result.block.end_reason =
                NceBlockEndReason::ControlFlow;
            result.status = NceBlockBuildStatus::Complete;
            result.success = true;
            result.fallback_pc = pc + 4;
            return result;
        }

        if (pc > std::numeric_limits<std::uint64_t>::max() - 4) {
            result.status = NceBlockBuildStatus::AddressOverflow;
            result.fallback_pc = pc;
            return result;
        }

        pc += 4;
    }

    result.block.fallthrough_pc = pc;
    result.block.end_reason =
        NceBlockEndReason::InstructionLimit;
    result.status = NceBlockBuildStatus::Complete;
    result.success = true;
    result.fallback_pc = pc;

    return result;
}

}
