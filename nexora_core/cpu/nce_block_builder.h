#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "cpu/decoder.h"
#include "memory/memory_manager.h"

namespace Nexora::CPU {

constexpr std::size_t NceDefaultMaxBlockInstructions = 64;
constexpr std::size_t NceMaximumBlockInstructions = 256;

struct NceBlockInstruction {
    std::uint64_t guest_pc = 0;
    DecodedInstruction decoded{};
};

enum class NceBlockEndReason : std::uint8_t {
    ControlFlow,
    InstructionLimit
};

struct NceBlock {
    std::uint64_t guest_start = 0;
    std::uint64_t fallthrough_pc = 0;
    std::vector<NceBlockInstruction> instructions;
    NceBlockEndReason end_reason =
        NceBlockEndReason::InstructionLimit;
};

enum class NceBlockBuildStatus : std::uint8_t {
    Complete,
    FetchFault,
    UnsupportedInstruction,
    InvalidArgument,
    AddressOverflow
};

struct NceBlockBuildResult {
    NceBlockBuildStatus status =
        NceBlockBuildStatus::InvalidArgument;

    NceBlock block{};

    // Dirección donde debe continuar el fallback si el bloque
    // termina por una instrucción no admitida o un fallo de fetch.
    std::uint64_t fallback_pc = 0;

    bool success = false;
    bool HasPartialBlock() const {
        return !block.instructions.empty();
    }
};

class NceBlockBuilder {
public:
    static NceBlockBuildResult Build(
        const Memory::MemoryManager& memory,
        std::uint64_t guest_entry,
        std::size_t max_instructions =
            NceDefaultMaxBlockInstructions
    );

private:
    static bool EndsBlock(InstructionType type);
};

}
