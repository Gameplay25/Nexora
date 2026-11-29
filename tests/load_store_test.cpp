#include <cstdint>
#include <iostream>
#include <limits>

#include "cpu/interpreter.h"
#include "memory/memory_manager.h"

using namespace Nexora::CPU;
using namespace Nexora::Memory;

static std::uint32_t Encode(
    bool load,
    unsigned size,
    unsigned immediate,
    unsigned rn,
    unsigned rt
) {
    const unsigned code =
        size == 1 ? 0 : size == 2 ? 1 : size == 4 ? 2 : 3;

    return 0x39000000U |
        (code << 30) |
        (load ? (1U << 22) : 0U) |
        (immediate << 10) |
        (rn << 5) |
        rt;
}

static bool Setup(
    MemoryManager& memory,
    MemoryPermission permissions =
        MemoryPermission::Read | MemoryPermission::Write
) {
    MemoryRegion region{};
    region.base_address = 0x1000;
    region.size = 0x1000;
    region.type = RegionType::MainRam;
    region.permissions = permissions;
    return memory.AddRegion(region);
}

int main() {
    for (unsigned size : {1U, 2U, 4U, 8U}) {
        MemoryManager memory;
        if (!Setup(memory)) return 1;

        CPUState state;
        state.WriteX(1, 0x1000);
        state.WriteX(2, 0xFEDCBA9876543210ULL);

        auto store = ARM64Decoder::Decode(
            Encode(false, size, 0, 1, 2)
        );
        auto load = ARM64Decoder::Decode(
            Encode(true, size, 0, 1, 3)
        );

        if (!store.IsValid() || !load.IsValid()) return 2;
        if (!ARM64Interpreter::Execute(state, store, memory)) return 3;
        if (!ARM64Interpreter::Execute(state, load, memory)) return 4;

        const std::uint64_t mask =
            size == 8 ? UINT64_MAX :
            size == 4 ? UINT32_MAX :
            size == 2 ? 0xFFFFULL : 0xFFULL;

        if (state.ReadX(3) !=
            (0xFEDCBA9876543210ULL & mask)) return 5;
    }

    std::cout << "LDR/STR de 8, 16, 32 y 64 bits: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 6;

        CPUState state;
        state.SetStackPointer(0x1000);
        state.WriteX(4, 0x123456789ABCDEF0ULL);

        auto store = ARM64Decoder::Decode(
            Encode(false, 8, 1, 31, 4)
        );
        auto load = ARM64Decoder::Decode(
            Encode(true, 8, 1, 31, 5)
        );

        if (!ARM64Interpreter::Execute(state, store, memory)) return 7;
        if (!ARM64Interpreter::Execute(state, load, memory)) return 8;
        if (state.ReadX(5) != 0x123456789ABCDEF0ULL) return 9;
    }

    std::cout << "SP como registro base y offset escalado: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 10;

        CPUState state;
        state.WriteX(1, 0x1FFF);
        state.WriteX(3, 0xAABBCCDD);

        auto load = ARM64Decoder::Decode(
            Encode(true, 4, 0, 1, 3)
        );

        if (ARM64Interpreter::Execute(state, load, memory)) return 11;
        if (state.ReadX(3) != 0xAABBCCDD) return 12;
    }

    std::cout << "Fallo fuera de rango sin alterar destino: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 13;

        CPUState state;
        state.WriteX(1, 0x1000);

        auto store_xzr = ARM64Decoder::Decode(
            Encode(false, 8, 0, 1, 31)
        );

        if (!ARM64Interpreter::Execute(state, store_xzr, memory)) return 14;

        std::uint64_t value = 1;
        if (!memory.Read64(0x1000, value) || value != 0) return 15;

        auto load_xzr = ARM64Decoder::Decode(
            Encode(true, 8, 0, 1, 31)
        );

        if (!ARM64Interpreter::Execute(state, load_xzr, memory)) return 16;
    }

    std::cout << "XZR como fuente y destino: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory, MemoryPermission::Read)) return 17;

        CPUState state;
        state.WriteX(1, 0x1000);
        state.WriteX(2, 0x12345678);

        auto load = ARM64Decoder::Decode(
            Encode(true, 4, 0, 1, 3)
        );
        auto store = ARM64Decoder::Decode(
            Encode(false, 4, 0, 1, 2)
        );

        if (!ARM64Interpreter::Execute(state, load, memory)) return 18;
        if (ARM64Interpreter::Execute(state, store, memory)) return 19;
    }

    std::cout << "Protección de memoria de solo lectura: OK\n";

    {
        CPUState state;
        state.WriteX(1, UINT64_MAX - 3);
        state.WriteX(3, 0xAABBCCDD);

        MemoryManager memory;
        if (!Setup(memory)) return 20;

        auto load = ARM64Decoder::Decode(
            Encode(true, 4, 1, 1, 3)
        );

        if (ARM64Interpreter::Execute(state, load, memory)) return 21;
        if (state.ReadX(3) != 0xAABBCCDD) return 22;
    }

    std::cout << "Rechazo de desbordamiento de dirección: OK\n";

    {
        auto signed_load = ARM64Decoder::Decode(0xF9800000U);
        auto simd_load = ARM64Decoder::Decode(
            Encode(true, 4, 0, 1, 2) | (1U << 26)
        );

        if (signed_load.IsValid()) return 23;
        if (simd_load.IsValid()) return 24;
    }

    std::cout << "Rechazo de variantes no implementadas y SIMD: OK\n";
    std::cout << "NEXORA LOAD/STORE: todas las pruebas superadas\n";

    return 0;
}
