#pragma once

#include <cstddef>
#include <cstdint>

#include "cpu/cpu_state.h"
#include "cpu/nce_block_builder.h"
#include "memory/memory_manager.h"

namespace Nexora::CPU {

enum class NceExecutionStatus : std::uint8_t {
    NativeBlockCompleted,
    InterpretedFallback,
    FetchFault,
    UnsupportedInstruction,
    InvalidArgument,
    NativeExecutionFault,
    InterpreterFault,
    AddressOverflow
};

struct NceExecutionResult {
    NceExecutionStatus status =
        NceExecutionStatus::InvalidArgument;

    std::uint64_t start_pc = 0;
    std::uint64_t end_pc = 0;

    std::size_t native_instruction_count = 0;
    std::size_t interpreted_instruction_count = 0;

    bool native_compile_failed = false;
    bool success = false;
};

class NceExecutionEngine {
public:
    static NceExecutionResult ExecuteBlock(
        CPUState& state,
        Memory::MemoryManager& memory,
        std::size_t max_instructions =
            NceDefaultMaxBlockInstructions
    );
};

}
