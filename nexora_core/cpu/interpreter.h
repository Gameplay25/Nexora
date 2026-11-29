#pragma once

#include <cstdint>

#include "cpu_state.h"
#include "decoder.h"
#include "memory/memory_manager.h"

namespace Nexora::CPU {

class ARM64Interpreter {
public:
    static bool Execute(
        CPUState& state,
        const DecodedInstruction& instruction
    );
    static bool Execute(CPUState& state, const DecodedInstruction& instruction, Memory::MemoryManager& memory);
};

}
