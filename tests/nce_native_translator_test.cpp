#include <cstdint>
#include <iostream>

#include "cpu/cpu_state.h"
#include "cpu/nce_native_translator.h"

using namespace Nexora::CPU;

static NceBlock MakeBlock(
    std::initializer_list<std::uint32_t> instructions
) {
    NceBlock block{};
    block.guest_start = 0x1000;

    std::uint64_t pc = block.guest_start;

    for (const auto raw : instructions) {
        block.instructions.push_back({
            pc,
            ARM64Decoder::Decode(raw)
        });
        pc += 4;
    }

    block.fallthrough_pc = pc;
    return block;
}

int main() {
    // ADD X0, X1, #1
    // SUB X2, X2, #1
    // ADD X3, X1, X2
    {
        const NceBlock block = MakeBlock({
            0x91000420U,
            0xD1000442U,
            0x8B020023U
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code ||
            compiled.translated_instruction_count != 3 ||
            compiled.code->HasFallback()) {
            return 1;
        }

        NceNativeContext context{};
        context.x[1] = 40;
        context.x[2] = 10;

        if (!compiled.code->Execute(context)) {
            return 2;
        }

        if (context.x[0] != 41 ||
            context.x[2] != 9 ||
            context.x[3] != 49 ||
            context.pc != 0x100CU) {
            std::cerr << "Resultados incorrectos en bloque nativo\n";
            return 3;
        }

        std::cout << "ADD/SUB nativos de 64 bits: OK\n";
    }

    // ADD W0, W1, #1.
    // El resultado de 32 bits debe limpiar la mitad superior.
    {
        const NceBlock block = MakeBlock({
            0x11000420U
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code) {
            return 4;
        }

        NceNativeContext context{};
        context.x[1] = 0xFFFFFFFF00000005ULL;

        if (!compiled.code->Execute(context) ||
            context.x[0] != 6 ||
            context.pc != 0x1004U) {
            return 5;
        }

        std::cout << "Operación W y extensión a 64 bits: OK\n";
    }

    // ADD X0, SP, #1 y ADD SP, SP, #16.
    {
        const NceBlock block = MakeBlock({
            0x910007E0U,
            0x910043FFU
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code) {
            return 6;
        }

        NceNativeContext context{};
        context.sp = 100;

        if (!compiled.code->Execute(context) ||
            context.x[0] != 101 ||
            context.sp != 116 ||
            context.pc != 0x1008U) {
            return 7;
        }

        std::cout << "Semántica de SP en ADD inmediato: OK\n";
    }

    // ADD X0, X1, XZR.
    {
        const NceBlock block = MakeBlock({
            0x8B1F0020U
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code) {
            return 8;
        }

        NceNativeContext context{};
        context.x[1] = 1234;

        if (!compiled.code->Execute(context) ||
            context.x[0] != 1234 ||
            context.pc != 0x1004U) {
            return 9;
        }

        std::cout << "Tratamiento de XZR: OK\n";
    }

    // Una instrucción no soportada conserva el fallback.
    {
        const NceBlock block = MakeBlock({
            0x91000420U,
            0xFFFFFFFFU
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code ||
            compiled.translated_instruction_count != 1 ||
            !compiled.code->HasFallback() ||
            compiled.fallback_pc != 0x1004) {
            return 10;
        }

        NceNativeContext context{};
        context.x[1] = 20;

        if (!compiled.code->Execute(context) ||
            context.x[0] != 21 ||
            context.pc != 0x1004U) {
            return 11;
        }

        std::cout << "Fallback tras instrucción no soportada: OK\n";
    }

    // Las instrucciones que actualizan NZCV aún no se traducen.
    {
        const NceBlock block = MakeBlock({
            0xB1000420U // ADDS X0, X1, #1
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (compiled.success ||
            compiled.status !=
                NceNativeCompileStatus::UnsupportedInstruction) {
            return 12;
        }

        std::cout << "Fallback para instrucciones con flags: OK\n";
    }

    // Integración directa con CPUState:
    // todos los registros, SP, PC y banderas deben conservarse
    // correctamente al entrar y salir del backend nativo.
    {
        const NceBlock block = MakeBlock({
            0x91000420U, // ADD X0, X1, #1
            0x910043FFU  // ADD SP, SP, #16
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code) {
            return 13;
        }

        CPUState state{};

        for (std::size_t i = 0; i < CPUState::GeneralRegisterCount; ++i) {
            state.WriteX(i, 0x100000000ULL + i * 0x101ULL);
        }

        state.WriteX(1, 41);
        state.SetStackPointer(0x8000);
        state.SetProgramCounter(0x1000);

        ProcessorFlags original_flags{};
        original_flags.negative = true;
        original_flags.zero = false;
        original_flags.carry = true;
        original_flags.overflow = true;
        state.SetFlags(original_flags);

        if (!compiled.code->Execute(state)) {
            return 14;
        }

        if (state.ReadX(0) != 42 ||
            state.ReadX(1) != 41 ||
            state.StackPointer() != 0x8010 ||
            state.ProgramCounter() != 0x1008) {
            std::cerr << "Estado CPUState incorrecto tras NCE\n";
            return 15;
        }

        for (std::size_t i = 2; i < CPUState::GeneralRegisterCount; ++i) {
            const std::uint64_t expected =
                0x100000000ULL + i * 0x101ULL;

            if (state.ReadX(i) != expected) {
                std::cerr << "Registro preservado incorrectamente: "
                          << i << "\n";
                return 16;
            }
        }

        const ProcessorFlags& flags = state.Flags();

        if (flags.negative != original_flags.negative ||
            flags.zero != original_flags.zero ||
            flags.carry != original_flags.carry ||
            flags.overflow != original_flags.overflow) {
            std::cerr << "Las banderas NZCV fueron alteradas\n";
            return 17;
        }

        std::cout << "Puente CPUState y preservación de registros: OK\n";
        std::cout << "Preservación de banderas NZCV: OK\n";
    }

    // La ejecución directa también debe devolver el PC exacto
    // cuando encuentra una instrucción que necesita fallback.
    {
        const NceBlock block = MakeBlock({
            0x91000420U,
            0xFFFFFFFFU
        });

        const auto compiled = NceNativeTranslator::Compile(block);

        if (!compiled.success || !compiled.code ||
            !compiled.code->HasFallback()) {
            return 18;
        }

        CPUState state{};
        state.WriteX(1, 99);
        state.SetProgramCounter(0x1000);

        if (!compiled.code->Execute(state) ||
            state.ReadX(0) != 100 ||
            state.ProgramCounter() != 0x1004) {
            return 19;
        }

        std::cout << "CPUState y continuidad hacia fallback: OK\n";
    }

    std::cout << "NEXORA NCE NATIVE TRANSLATOR: PASS\n";
    return 0;
}
