#pragma once

#include <cstdint>

#include "cpu_state.h"
#include "decoder.h"

namespace Nexora::CPU {

class ARM64Interpreter {
public:
    static bool Execute(
        CPUState& state,
        const DecodedInstruction& instruction
    );
};

}
