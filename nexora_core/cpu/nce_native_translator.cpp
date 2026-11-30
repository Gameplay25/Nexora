#include "nce_native_translator.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

namespace Nexora::CPU {

namespace {

static_assert(std::is_standard_layout_v<NceNativeContext>);
static_assert(offsetof(NceNativeContext, x) == 0);
static_assert(offsetof(NceNativeContext, sp) == 31 * 8);
static_assert(offsetof(NceNativeContext, pc) == 32 * 8);

constexpr std::uint8_t HostContextRegister = 0;
constexpr std::uint8_t HostLeftRegister = 9;
constexpr std::uint8_t HostRightRegister = 10;
constexpr std::uint8_t HostResultRegister = 11;

bool Emit(std::vector<std::uint32_t>& code, std::uint32_t instruction) {
    code.push_back(instruction);
    return true;
}

bool EmitLoad(
    std::vector<std::uint32_t>& code,
    std::uint8_t target,
    std::size_t offset
) {
    if ((offset & 7U) != 0 || offset / 8 > 0xFFF) {
        return false;
    }

    // LDR Xtarget, [X0, #offset]
    const std::uint32_t instruction =
        0xF9400000U |
        (static_cast<std::uint32_t>(offset / 8) << 10) |
        (static_cast<std::uint32_t>(HostContextRegister) << 5) |
        target;

    return Emit(code, instruction);
}

bool EmitStore(
    std::vector<std::uint32_t>& code,
    std::uint8_t source,
    std::size_t offset
) {
    if ((offset & 7U) != 0 || offset / 8 > 0xFFF) {
        return false;
    }

    // STR Xsource, [X0, #offset]
    const std::uint32_t instruction =
        0xF9000000U |
        (static_cast<std::uint32_t>(offset / 8) << 10) |
        (static_cast<std::uint32_t>(HostContextRegister) << 5) |
        source;

    return Emit(code, instruction);
}

bool EmitZero(
    std::vector<std::uint32_t>& code,
    std::uint8_t target,
    bool is_64_bit
) {
    // MOV Xtarget, XZR / MOV Wtarget, WZR.
    const std::uint32_t base =
        is_64_bit ? 0xAA1F03E0U : 0x2A1F03E0U;

    return Emit(code, base | target);
}

bool EmitReadGuestRegister(
    std::vector<std::uint32_t>& code,
    std::uint8_t guest_register,
    std::uint8_t host_register,
    bool is_64_bit,
    bool register_31_is_sp
) {
    if (guest_register == 31) {
        if (register_31_is_sp) {
            return EmitLoad(
                code,
                host_register,
                offsetof(NceNativeContext, sp)
            );
        }

        return EmitZero(code, host_register, is_64_bit);
    }

    return EmitLoad(
        code,
        host_register,
        offsetof(NceNativeContext, x) +
            static_cast<std::size_t>(guest_register) * sizeof(std::uint64_t)
    );
}

bool EmitWriteGuestRegister(
    std::vector<std::uint32_t>& code,
    std::uint8_t guest_register,
    std::uint8_t host_register,
    bool register_31_is_sp
) {
    if (guest_register == 31) {
        if (!register_31_is_sp) {
            return true;
        }

        return EmitStore(
            code,
            host_register,
            offsetof(NceNativeContext, sp)
        );
    }

    return EmitStore(
        code,
        host_register,
        offsetof(NceNativeContext, x) +
            static_cast<std::size_t>(guest_register) * sizeof(std::uint64_t)
    );
}

bool TranslateAddSubImmediate(
    std::vector<std::uint32_t>& code,
    const DecodedInstruction& instruction
) {
    // El primer backend no modifica NZCV.
    if (instruction.set_flags ||
        instruction.shift_amount > 12 ||
        (instruction.shift_amount != 0 &&
         instruction.shift_amount != 12)) {
        return false;
    }

    if (!EmitReadGuestRegister(
        code,
        instruction.rn,
        HostLeftRegister,
        instruction.is_64_bit,
        true
    )) {
        return false;
    }

    // ADD/SUB immediate, usando W o X según el ancho guest.
    std::uint32_t opcode = instruction.is_64_bit
        ? 0x91000000U
        : 0x11000000U;

    if (instruction.subtract) {
        opcode |= 0x40000000U;
    }

    opcode |=
        (static_cast<std::uint32_t>(instruction.shift_amount == 12) << 22) |
        (static_cast<std::uint32_t>(instruction.immediate) << 10) |
        (static_cast<std::uint32_t>(HostLeftRegister) << 5) |
        HostResultRegister;

    Emit(code, opcode);

    return EmitWriteGuestRegister(
        code,
        instruction.rd,
        HostResultRegister,
        true
    );
}

bool TranslateAddSubRegister(
    std::vector<std::uint32_t>& code,
    const DecodedInstruction& instruction
) {
    if (instruction.set_flags ||
        instruction.shift == ShiftType::ROR ||
        static_cast<unsigned>(instruction.shift) > 2) {
        return false;
    }

    const unsigned maximum_shift =
        instruction.is_64_bit ? 63U : 31U;

    if (instruction.shift_amount > maximum_shift) {
        return false;
    }

    // En ADD/SUB shifted register, el registro 31 representa ZR.
    if (!EmitReadGuestRegister(
        code,
        instruction.rn,
        HostLeftRegister,
        instruction.is_64_bit,
        false
    )) {
        return false;
    }

    if (!EmitReadGuestRegister(
        code,
        instruction.rm,
        HostRightRegister,
        instruction.is_64_bit,
        false
    )) {
        return false;
    }

    std::uint32_t opcode = instruction.is_64_bit
        ? 0x8B000000U
        : 0x0B000000U;

    if (instruction.subtract) {
        opcode |= 0x40000000U;
    }

    opcode |=
        (static_cast<std::uint32_t>(instruction.shift) << 22) |
        (static_cast<std::uint32_t>(HostRightRegister) << 16) |
        (static_cast<std::uint32_t>(instruction.shift_amount) << 10) |
        (static_cast<std::uint32_t>(HostLeftRegister) << 5) |
        HostResultRegister;

    Emit(code, opcode);

    // El destino 31 es XZR/WZR en esta variante.
    return EmitWriteGuestRegister(
        code,
        instruction.rd,
        HostResultRegister,
        false
    );
}

bool EmitSetGuestPc(
    std::vector<std::uint32_t>& code,
    std::uint64_t guest_pc
) {
    constexpr std::uint8_t target = 12;

    // MOVZ X12 con los 16 bits inferiores.
    Emit(
        code,
        0xD2800000U |
        static_cast<std::uint32_t>(guest_pc & 0xFFFFU) << 5 |
        target
    );

    // Completar los 48 bits superiores mediante MOVK.
    for (unsigned shift = 16; shift < 64; shift += 16) {
        const std::uint32_t immediate =
            static_cast<std::uint32_t>(
                (guest_pc >> shift) & 0xFFFFU
            );

        Emit(
            code,
            0xF2800000U |
            ((shift / 16) << 21) |
            (immediate << 5) |
            target
        );
    }

    return EmitStore(
        code,
        target,
        offsetof(NceNativeContext, pc)
    );
}

bool TranslateInstruction(
    std::vector<std::uint32_t>& code,
    const DecodedInstruction& instruction
) {
    if (!instruction.IsValid()) {
        return false;
    }

    switch (instruction.type) {
        case InstructionType::AddSubImmediate:
            return TranslateAddSubImmediate(code, instruction);

        case InstructionType::AddSubShiftedRegister:
            return TranslateAddSubRegister(code, instruction);

        default:
            return false;
    }
}

}

bool NceNativeCodeBlock::Execute(
    NceNativeContext& context
) const {
    void* address = memory_.ExecutableAddress();

    if (address == nullptr) {
        return false;
    }

    const auto entry = reinterpret_cast<EntryPoint>(address);
    entry(&context);
    return true;
}

bool NceNativeCodeBlock::Execute(CPUState& state) const {
    NceNativeContext context{};

    // Importar el estado guest completo.
    for (std::size_t i = 0; i < CPUState::GeneralRegisterCount; ++i) {
        context.x[i] = state.ReadX(i);
    }

    context.sp = state.StackPointer();
    context.pc = state.ProgramCounter();

    // Si no se puede ejecutar, CPUState permanece intacto.
    if (!Execute(context)) {
        return false;
    }

    // Exportar los registros generales.
    for (std::size_t i = 0; i < CPUState::GeneralRegisterCount; ++i) {
        if (!state.WriteX(i, context.x[i])) {
            return false;
        }
    }

    state.SetStackPointer(context.sp);
    state.SetProgramCounter(context.pc);

    // NZCV permanece intacto: este backend no traduce
    // instrucciones que modifiquen las banderas.
    return true;
}

std::size_t NceNativeCodeBlock::TranslatedInstructionCount() const {
    return translated_instruction_count_;
}

std::uint64_t NceNativeCodeBlock::FallbackPC() const {
    return fallback_pc_;
}

bool NceNativeCodeBlock::HasFallback() const {
    return has_fallback_;
}

NceNativeCompileResult NceNativeTranslator::Compile(
    const NceBlock& block
) {
    NceNativeCompileResult result{};

    if (block.instructions.empty()) {
        result.status = NceNativeCompileStatus::EmptyBlock;
        result.fallback_pc = block.guest_start;
        return result;
    }

    std::vector<std::uint32_t> machine_code;
    machine_code.reserve(block.instructions.size() * 4 + 1);

    std::size_t translated = 0;
    std::uint64_t fallback_pc = block.fallthrough_pc;
    bool has_fallback = false;

    for (const auto& instruction : block.instructions) {
        const std::size_t old_size = machine_code.size();

        if (!TranslateInstruction(machine_code, instruction.decoded)) {
            machine_code.resize(old_size);
            fallback_pc = instruction.guest_pc;
            has_fallback = true;
            break;
        }

        ++translated;
    }

    if (translated == 0) {
        result.status = NceNativeCompileStatus::UnsupportedInstruction;
        result.fallback_pc = fallback_pc;
        return result;
    }

    // Publicar el PC guest de continuación o fallback.
    if (!EmitSetGuestPc(machine_code, fallback_pc)) {
        result.status = NceNativeCompileStatus::WriteFailed;
        result.fallback_pc = fallback_pc;
        return result;
    }

    // RET: vuelve al llamador C++.
    machine_code.push_back(0xD65F03C0U);

    if (machine_code.size() >
        std::numeric_limits<std::size_t>::max() / sizeof(std::uint32_t)) {
        result.status = NceNativeCompileStatus::AllocationFailed;
        result.fallback_pc = fallback_pc;
        return result;
    }

    const std::size_t byte_size =
        machine_code.size() * sizeof(std::uint32_t);

    auto compiled = std::make_unique<NceNativeCodeBlock>();

    if (!compiled->memory_.Allocate(byte_size)) {
        result.status = NceNativeCompileStatus::AllocationFailed;
        result.fallback_pc = fallback_pc;
        return result;
    }

    if (!compiled->memory_.Write(
        0,
        machine_code.data(),
        byte_size
    )) {
        result.status = NceNativeCompileStatus::WriteFailed;
        result.fallback_pc = fallback_pc;
        return result;
    }

    if (!compiled->memory_.Seal()) {
        result.status = NceNativeCompileStatus::SealFailed;
        result.fallback_pc = fallback_pc;
        return result;
    }

    compiled->translated_instruction_count_ = translated;
    compiled->fallback_pc_ = fallback_pc;
    compiled->has_fallback_ = has_fallback;

    result.status = NceNativeCompileStatus::Success;
    result.fallback_pc = fallback_pc;
    result.translated_instruction_count = translated;
    result.success = true;
    result.code = std::move(compiled);

    return result;
}

}
