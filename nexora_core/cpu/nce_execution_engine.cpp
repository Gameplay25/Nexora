#include "nce_execution_engine.h"

#include <limits>

#include "cpu/interpreter.h"
#include "cpu/nce_native_translator.h"

namespace Nexora::CPU {

namespace {

bool IsControlFlow(InstructionType type) {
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

bool ConditionPassed(
    const ProcessorFlags& flags,
    std::uint8_t condition
) {
    switch (condition) {
        case 0:  return flags.zero;
        case 1:  return !flags.zero;
        case 2:  return flags.carry;
        case 3:  return !flags.carry;
        case 4:  return flags.negative;
        case 5:  return !flags.negative;
        case 6:  return flags.overflow;
        case 7:  return !flags.overflow;
        case 8:  return flags.carry && !flags.zero;
        case 9:  return !flags.carry || flags.zero;
        case 10: return flags.negative == flags.overflow;
        case 11: return flags.negative != flags.overflow;
        case 12:
            return !flags.zero &&
                flags.negative == flags.overflow;
        case 13:
            return flags.zero ||
                flags.negative != flags.overflow;
        case 14:
        case 15:
            return true;
        default:
            return false;
    }
}

bool BranchWillBeTaken(
    const CPUState& state,
    const DecodedInstruction& instruction
) {
    switch (instruction.type) {
        case InstructionType::BranchImmediate:
        case InstructionType::BranchRegister:
        case InstructionType::BranchLinkRegister:
        case InstructionType::ReturnRegister:
            return true;

        case InstructionType::BranchConditional:
            return ConditionPassed(
                state.Flags(),
                instruction.condition
            );

        case InstructionType::BranchCompareZero: {
            const std::uint64_t value =
                instruction.rd == 31
                    ? 0
                    : instruction.is_64_bit
                        ? state.ReadX(instruction.rd)
                        : state.ReadW(instruction.rd);

            const bool is_zero = value == 0;

            return instruction.branch_nonzero
                ? !is_zero
                : is_zero;
        }

        case InstructionType::BranchTestBit: {
            const std::uint64_t value =
                instruction.rd == 31
                    ? 0
                    : instruction.is_64_bit
                        ? state.ReadX(instruction.rd)
                        : state.ReadW(instruction.rd);

            const bool bit_is_set =
                ((value >> instruction.bit_position) & 1ULL) != 0;

            return instruction.branch_nonzero
                ? bit_is_set
                : !bit_is_set;
        }

        default:
            return false;
    }
}

NceExecutionResult MakeResult(
    NceExecutionStatus status,
    std::uint64_t start_pc,
    std::uint64_t end_pc
) {
    NceExecutionResult result{};
    result.status = status;
    result.start_pc = start_pc;
    result.end_pc = end_pc;
    return result;
}

}

NceExecutionResult NceExecutionEngine::ExecuteBlock(
    CPUState& state,
    Memory::MemoryManager& memory,
    std::size_t max_instructions
) {
    const std::uint64_t start_pc = state.ProgramCounter();

    auto result = MakeResult(
        NceExecutionStatus::InvalidArgument,
        start_pc,
        start_pc
    );

    const NceBlockBuildResult built =
        NceBlockBuilder::Build(
            memory,
            start_pc,
            max_instructions
        );

    if (built.status == NceBlockBuildStatus::InvalidArgument) {
        return result;
    }

    if (built.status == NceBlockBuildStatus::AddressOverflow) {
        result.status = NceExecutionStatus::AddressOverflow;
        return result;
    }

    if (built.block.instructions.empty()) {
        if (built.status == NceBlockBuildStatus::FetchFault) {
            result.status = NceExecutionStatus::FetchFault;
            return result;
        }

        if (built.status ==
            NceBlockBuildStatus::UnsupportedInstruction) {
            result.status =
                NceExecutionStatus::UnsupportedInstruction;
            return result;
        }

        return result;
    }

    const NceNativeCompileResult compiled =
        NceNativeTranslator::Compile(built.block);

    std::size_t native_count = 0;

    if (compiled.success && compiled.code) {
        if (!compiled.code->Execute(state)) {
            result.status =
                NceExecutionStatus::NativeExecutionFault;
            result.end_pc = state.ProgramCounter();
            return result;
        }

        native_count = compiled.translated_instruction_count;

        if (native_count > built.block.instructions.size()) {
            result.status =
                NceExecutionStatus::NativeExecutionFault;
            result.end_pc = state.ProgramCounter();
            return result;
        }

        const std::uint64_t expected_pc =
            native_count < built.block.instructions.size()
                ? built.block.instructions[native_count].guest_pc
                : built.block.fallthrough_pc;

        if (state.ProgramCounter() != expected_pc) {
            result.status =
                NceExecutionStatus::NativeExecutionFault;
            result.end_pc = state.ProgramCounter();
            return result;
        }
    } else {
        result.native_compile_failed =
            compiled.status !=
                NceNativeCompileStatus::UnsupportedInstruction &&
            compiled.status !=
                NceNativeCompileStatus::EmptyBlock;
    }

    result.native_instruction_count = native_count;

    // El prefijo nativo ya terminó. Interpretar todas las
    // instrucciones válidas restantes del bloque.
    for (std::size_t index = native_count;
         index < built.block.instructions.size();
         ++index) {

        const NceBlockInstruction& entry =
            built.block.instructions[index];

        const DecodedInstruction& instruction =
            entry.decoded;

        const std::uint64_t instruction_pc = entry.guest_pc;

        if (state.ProgramCounter() != instruction_pc) {
            result.status =
                NceExecutionStatus::InterpreterFault;
            result.end_pc = state.ProgramCounter();
            return result;
        }

        if (instruction_pc >
            std::numeric_limits<std::uint64_t>::max() - 4) {
            result.status = NceExecutionStatus::AddressOverflow;
            result.end_pc = state.ProgramCounter();
            return result;
        }

        const bool control_flow =
            IsControlFlow(instruction.type);

        // Debe calcularse antes de Execute: una rama tomada
        // también puede saltar a su propia dirección.
        const bool branch_taken =
            control_flow &&
            BranchWillBeTaken(state, instruction);

        if (!ARM64Interpreter::Execute(
            state,
            instruction,
            memory
        )) {
            result.status =
                NceExecutionStatus::InterpreterFault;
            result.end_pc = state.ProgramCounter();
            return result;
        }

        ++result.interpreted_instruction_count;

        if (control_flow) {
            // El intérprete deja el PC intacto cuando una rama
            // condicional no se toma.
            if (!branch_taken) {
                state.SetProgramCounter(instruction_pc + 4);
            }

            // El constructor garantiza que el flujo de control
            // es la última instrucción del bloque.
            break;
        }

        // Instrucción normal: el intérprete no incrementa PC.
        state.SetProgramCounter(instruction_pc + 4);
    }

    result.end_pc = state.ProgramCounter();

    if (built.status == NceBlockBuildStatus::FetchFault) {
        result.status = NceExecutionStatus::FetchFault;
        return result;
    }

    if (built.status ==
        NceBlockBuildStatus::UnsupportedInstruction) {
        result.status =
            NceExecutionStatus::UnsupportedInstruction;
        return result;
    }

    if (built.status != NceBlockBuildStatus::Complete) {
        result.status = NceExecutionStatus::InvalidArgument;
        return result;
    }

    if (result.interpreted_instruction_count != 0) {
        result.status = NceExecutionStatus::InterpretedFallback;
    } else {
        result.status = NceExecutionStatus::NativeBlockCompleted;
    }

    result.success = true;
    return result;
}

}
