#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "cpu/cpu_state.h"
#include "cpu/nce_block_builder.h"
#include "cpu/nce_executable_memory.h"

namespace Nexora::CPU {

struct NceNativeContext {
    std::array<std::uint64_t, 31> x{};
    std::uint64_t sp = 0;
    std::uint64_t pc = 0;
};

enum class NceNativeCompileStatus : std::uint8_t {
    Success,
    EmptyBlock,
    UnsupportedInstruction,
    InvalidInstruction,
    AllocationFailed,
    WriteFailed,
    SealFailed
};

class NceNativeCodeBlock {
public:
    using EntryPoint = void (*)(NceNativeContext*);

    NceNativeCodeBlock() = default;

    NceNativeCodeBlock(const NceNativeCodeBlock&) = delete;
    NceNativeCodeBlock& operator=(const NceNativeCodeBlock&) = delete;

    bool Execute(NceNativeContext& context) const;
    bool Execute(CPUState& state) const;

    std::size_t TranslatedInstructionCount() const;
    std::uint64_t FallbackPC() const;
    bool HasFallback() const;

private:
    friend class NceNativeTranslator;

    NceExecutableMemory memory_;
    std::size_t translated_instruction_count_ = 0;
    std::uint64_t fallback_pc_ = 0;
    bool has_fallback_ = false;
};

struct NceNativeCompileResult {
    NceNativeCompileStatus status =
        NceNativeCompileStatus::EmptyBlock;

    std::unique_ptr<NceNativeCodeBlock> code;

    std::uint64_t fallback_pc = 0;
    std::size_t translated_instruction_count = 0;

    bool success = false;
};

class NceNativeTranslator {
public:
    static NceNativeCompileResult Compile(
        const NceBlock& block
    );
};

}
