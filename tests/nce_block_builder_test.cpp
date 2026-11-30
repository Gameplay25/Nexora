#include <array>
#include <cstdint>
#include <iostream>

#include "cpu/nce_block_builder.h"

using namespace Nexora;

static bool AddCodeRegion(
    Memory::MemoryManager& memory,
    std::uint64_t base,
    std::uint64_t size,
    Memory::MemoryPermission permissions
) {
    return memory.AddRegion({
        base,
        size,
        Memory::RegionType::MainRam,
        permissions
    });
}

int main() {
    constexpr std::uint64_t Base = 0x1000;

    // Bloque: ADD, ADD, B.
    {
        Memory::MemoryManager memory;

        if (!AddCodeRegion(
            memory, Base, 0x1000,
            Memory::MemoryPermission::Read |
            Memory::MemoryPermission::Write |
            Memory::MemoryPermission::Execute
        )) return 1;

        const std::array<std::uint32_t, 3> code = {
            0x91000420U, // ADD X0, X1, #1
            0x91000842U, // ADD X2, X2, #2
            0x14000002U  // B +8
        };

        if (!memory.WriteBlock(
            Base,
            reinterpret_cast<const std::uint8_t*>(code.data()),
            sizeof(code)
        )) return 2;

        const auto result = CPU::NceBlockBuilder::Build(
            memory, Base
        );

        if (!result.success ||
            result.status != CPU::NceBlockBuildStatus::Complete ||
            result.block.instructions.size() != 3 ||
            result.block.instructions[0].guest_pc != Base ||
            result.block.instructions[2].decoded.type !=
                CPU::InstructionType::BranchImmediate ||
            result.block.end_reason !=
                CPU::NceBlockEndReason::ControlFlow ||
            result.block.fallthrough_pc != Base + 12) {
            return 3;
        }

        std::cout << "Bloque termina en control de flujo: OK\n";
    }

    // No debe ejecutar/fetch desde una región sin Execute.
    {
        Memory::MemoryManager memory;

        if (!AddCodeRegion(
            memory, Base, 0x1000,
            Memory::MemoryPermission::Read |
            Memory::MemoryPermission::Write
        )) return 4;

        const std::uint32_t instruction = 0x91000420U;

        if (!memory.WriteBlock(
            Base,
            reinterpret_cast<const std::uint8_t*>(&instruction),
            sizeof(instruction)
        )) return 5;

        std::uint32_t fetched = 0;

        if (memory.Fetch32(Base, fetched)) return 6;

        const auto result = CPU::NceBlockBuilder::Build(
            memory, Base
        );

        if (result.success ||
            result.status != CPU::NceBlockBuildStatus::FetchFault ||
            result.HasPartialBlock() ||
            result.fallback_pc != Base) {
            return 7;
        }

        std::cout << "Protección del permiso Execute: OK\n";
    }

    // Instrucción desconocida: conserva el prefijo y marca fallback.
    {
        Memory::MemoryManager memory;

        if (!AddCodeRegion(
            memory, Base, 0x1000,
            Memory::MemoryPermission::Read |
            Memory::MemoryPermission::Write |
            Memory::MemoryPermission::Execute
        )) return 8;

        const std::array<std::uint32_t, 2> code = {
            0x91000420U,
            0xFFFFFFFFU
        };

        if (!memory.WriteBlock(
            Base,
            reinterpret_cast<const std::uint8_t*>(code.data()),
            sizeof(code)
        )) return 9;

        const auto result = CPU::NceBlockBuilder::Build(
            memory, Base
        );

        if (result.success ||
            result.status !=
                CPU::NceBlockBuildStatus::UnsupportedInstruction ||
            result.block.instructions.size() != 1 ||
            result.fallback_pc != Base + 4) {
            return 10;
        }

        std::cout << "Fallback en instrucción no soportada: OK\n";
    }

    // Límite configurable de instrucciones.
    {
        Memory::MemoryManager memory;

        if (!AddCodeRegion(
            memory, Base, 0x1000,
            Memory::MemoryPermission::Read |
            Memory::MemoryPermission::Write |
            Memory::MemoryPermission::Execute
        )) return 11;

        const std::array<std::uint32_t, 2> code = {
            0x91000420U,
            0x91000842U
        };

        if (!memory.WriteBlock(
            Base,
            reinterpret_cast<const std::uint8_t*>(code.data()),
            sizeof(code)
        )) return 12;

        const auto result = CPU::NceBlockBuilder::Build(
            memory, Base, 1
        );

        if (!result.success ||
            result.block.instructions.size() != 1 ||
            result.block.end_reason !=
                CPU::NceBlockEndReason::InstructionLimit ||
            result.block.fallthrough_pc != Base + 4) {
            return 13;
        }

        std::cout << "Límite de instrucciones del bloque: OK\n";
    }

    // Rechaza entrada desalineada y límite excesivo.
    {
        Memory::MemoryManager memory;

        const auto unaligned = CPU::NceBlockBuilder::Build(
            memory, Base + 2
        );

        const auto oversized = CPU::NceBlockBuilder::Build(
            memory, Base, CPU::NceMaximumBlockInstructions + 1
        );

        if (unaligned.status !=
                CPU::NceBlockBuildStatus::InvalidArgument ||
            oversized.status !=
                CPU::NceBlockBuildStatus::InvalidArgument) {
            return 14;
        }

        std::cout << "Validación de parámetros: OK\n";
    }

    std::cout << "NEXORA NCE BLOCK BUILDER: PASS\n";
    return 0;
}
