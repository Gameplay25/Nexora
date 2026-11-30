#include <cstdint>
#include <iostream>

#include "cpu/nce_execution_engine.h"

using namespace Nexora::CPU;
using namespace Nexora::Memory;

namespace {

constexpr std::uint64_t Base = 0x1000;

bool Setup(
    MemoryManager& memory,
    std::uint64_t size = 0x1000,
    MemoryPermission permissions =
        MemoryPermission::Read |
        MemoryPermission::Write |
        MemoryPermission::Execute
) {
    MemoryRegion region{};
    region.base_address = Base;
    region.size = size;
    region.type = RegionType::MainRam;
    region.permissions = permissions;

    return memory.AddRegion(region);
}

bool Put(
    MemoryManager& memory,
    std::uint64_t address,
    std::uint32_t instruction
) {
    return memory.Write32(address, instruction);
}

bool Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        return false;
    }

    std::cout << "OK: " << message << "\n";
    return true;
}

bool TestNativeBlock() {
    MemoryManager memory;
    if (!Setup(memory)) return false;

    if (!Put(memory, Base, 0x91000420U)) return false;
    if (!Put(memory, Base + 4, 0x91000442U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(1, 41);
    state.WriteX(2, 8);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 2);

    return
        Check(result.success, "Bloque nativo completado") &&
        Check(
            result.status ==
                NceExecutionStatus::NativeBlockCompleted,
            "Estado de ejecucion nativa"
        ) &&
        Check(result.native_instruction_count == 2,
              "Dos instrucciones traducidas") &&
        Check(result.interpreted_instruction_count == 0,
              "Sin fallback interpretado") &&
        Check(state.ReadX(0) == 42 && state.ReadX(2) == 9,
              "Resultados ADD correctos") &&
        Check(state.ProgramCounter() == Base + 8,
              "PC al final del bloque nativo");
}

bool TestMixedExecution() {
    MemoryManager memory;
    if (!Setup(memory)) return false;

    // ADD X0, X1, #1
    // MOVZ X2, #0x1234
    if (!Put(memory, Base, 0x91000420U)) return false;
    if (!Put(memory, Base + 4, 0xD2824682U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(1, 9);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 2);

    return
        Check(result.success, "Bloque hibrido completado") &&
        Check(
            result.status ==
                NceExecutionStatus::InterpretedFallback,
            "Fallback al interprete"
        ) &&
        Check(result.native_instruction_count == 1,
              "Prefijo nativo de una instruccion") &&
        Check(result.interpreted_instruction_count == 1,
              "MOVZ ejecutado por interprete") &&
        Check(state.ReadX(0) == 10,
              "Resultado nativo conservado") &&
        Check(state.ReadX(2) == 0x1234,
              "Resultado MOVZ correcto") &&
        Check(state.ProgramCounter() == Base + 8,
              "PC tras ejecucion hibrida");
}

bool TestUnconditionalBranch() {
    MemoryManager memory;
    if (!Setup(memory)) return false;

    // ADD X0, X1, #1
    // B +8
    if (!Put(memory, Base, 0x91000420U)) return false;
    if (!Put(memory, Base + 4, 0x14000002U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(1, 20);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 8);

    return
        Check(result.success, "Bloque con salto completado") &&
        Check(result.native_instruction_count == 1,
              "Prefijo anterior al salto traducido") &&
        Check(result.interpreted_instruction_count == 1,
              "Salto ejecutado por interprete") &&
        Check(state.ReadX(0) == 21,
              "Prefijo ejecutado una sola vez") &&
        Check(state.ProgramCounter() == Base + 12,
              "Destino de B +8 correcto");
}

bool TestConditionalBranchNotTaken() {
    MemoryManager memory;
    if (!Setup(memory)) return false;

    // CBZ X0, +8
    if (!Put(memory, Base, 0xB4000040U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(0, 1);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 4);

    return
        Check(result.success, "CBZ no tomado ejecutado") &&
        Check(
            result.status ==
                NceExecutionStatus::InterpretedFallback,
            "Fallback de rama condicional"
        ) &&
        Check(state.ProgramCounter() == Base + 4,
              "PC avanza cuando CBZ no se toma");
}

bool TestConditionalBranchTaken() {
    MemoryManager memory;
    if (!Setup(memory)) return false;

    // CBZ X0, +8
    if (!Put(memory, Base, 0xB4000040U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(0, 0);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 4);

    return
        Check(result.success, "CBZ tomado ejecutado") &&
        Check(state.ProgramCounter() == Base + 8,
              "Destino de CBZ tomado correcto");
}

bool TestFetchFaultAfterMixedPrefix() {
    MemoryManager memory;
    if (!Setup(memory, 8)) return false;

    // ADD X0, X1, #1
    // MOVZ X2, #0x1234
    if (!Put(memory, Base, 0x91000420U)) return false;
    if (!Put(memory, Base + 4, 0xD2824682U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(1, 4);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 8);

    return
        Check(
            result.status == NceExecutionStatus::FetchFault,
            "Fallo de fetch conservado"
        ) &&
        Check(result.native_instruction_count == 1,
              "Prefijo nativo ejecutado antes del fallo") &&
        Check(result.interpreted_instruction_count == 1,
              "Instruccion valida interpretada antes del fallo") &&
        Check(state.ReadX(0) == 5 && state.ReadX(2) == 0x1234,
              "Todas las instrucciones validas ejecutadas") &&
        Check(state.ProgramCounter() == Base + 8,
              "PC apunta al fetch fallido");
}

bool TestUnsupportedAfterMixedPrefix() {
    MemoryManager memory;
    if (!Setup(memory, 12)) return false;

    if (!Put(memory, Base, 0x91000420U)) return false;
    if (!Put(memory, Base + 4, 0xD2824682U)) return false;
    if (!Put(memory, Base + 8, 0xFFFFFFFFU)) return false;

    CPUState state;
    state.SetProgramCounter(Base);
    state.WriteX(1, 6);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory, 8);

    return
        Check(
            result.status ==
                NceExecutionStatus::UnsupportedInstruction,
            "Instruccion no soportada detectada"
        ) &&
        Check(result.native_instruction_count == 1,
              "Prefijo nativo ejecutado") &&
        Check(result.interpreted_instruction_count == 1,
              "Prefijo valido interpretado") &&
        Check(state.ReadX(0) == 7 && state.ReadX(2) == 0x1234,
              "Instrucciones validas anteriores ejecutadas") &&
        Check(state.ProgramCounter() == Base + 8,
              "PC conserva la instruccion no soportada");
}

bool TestExecutePermission() {
    MemoryManager memory;

    if (!Setup(
        memory,
        0x1000,
        MemoryPermission::Read | MemoryPermission::Write
    )) {
        return false;
    }

    if (!Put(memory, Base, 0x91000420U)) return false;

    CPUState state;
    state.SetProgramCounter(Base);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory);

    return
        Check(
            result.status == NceExecutionStatus::FetchFault,
            "Permiso Execute obligatorio"
        ) &&
        Check(state.ProgramCounter() == Base,
              "PC no cambia ante fetch fault");
}

bool TestInvalidEntry() {
    MemoryManager memory;
    if (!Setup(memory)) return false;

    CPUState state;
    state.SetProgramCounter(Base + 2);

    const auto result =
        NceExecutionEngine::ExecuteBlock(state, memory);

    return
        Check(
            result.status == NceExecutionStatus::InvalidArgument,
            "Entrada desalineada rechazada"
        ) &&
        Check(state.ProgramCounter() == Base + 2,
              "Estado preservado ante argumento invalido");
}

}

int main() {
    if (!TestNativeBlock()) return 1;
    if (!TestMixedExecution()) return 2;
    if (!TestUnconditionalBranch()) return 3;
    if (!TestConditionalBranchNotTaken()) return 4;
    if (!TestConditionalBranchTaken()) return 5;
    if (!TestFetchFaultAfterMixedPrefix()) return 6;
    if (!TestUnsupportedAfterMixedPrefix()) return 7;
    if (!TestExecutePermission()) return 8;
    if (!TestInvalidEntry()) return 9;

    std::cout << "\nNEXORA NCE EXECUTION ENGINE: PASS\n";
    return 0;
}
