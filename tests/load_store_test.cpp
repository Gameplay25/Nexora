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

static std::uint32_t EncodeIndexed(
    bool load, unsigned size, int offset,
    unsigned mode, unsigned rn, unsigned rt
) {
    const unsigned code =
        size == 1 ? 0 : size == 2 ? 1 : size == 4 ? 2 : 3;

    return 0x38000000U |
        (code << 30) |
        (load ? (1U << 22) : 0U) |
        ((static_cast<unsigned>(offset) & 0x1FFU) << 12) |
        (mode << 10) |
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
    {
        MemoryManager memory;
        if (!Setup(memory)) return 25;

        CPUState state;
        state.WriteX(1, 0x1010);

        if (!memory.Write64(0x1008, 0x1122334455667788ULL)) return 26;

        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 8, -8, 3, 1, 3)
        );

        if (!load.IsValid()) return 27;
        if (!ARM64Interpreter::Execute(state, load, memory)) return 28;
        if (state.ReadX(3) != 0x1122334455667788ULL) return 29;
        if (state.ReadX(1) != 0x1008) return 30;
    }

    std::cout << "LDR pre-indexado con offset negativo: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 31;

        CPUState state;
        state.WriteX(1, 0x1000);

        if (!memory.Write64(0x1000, 0x8877665544332211ULL)) return 32;

        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 8, 8, 1, 1, 3)
        );

        if (!ARM64Interpreter::Execute(state, load, memory)) return 33;
        if (state.ReadX(3) != 0x8877665544332211ULL) return 34;
        if (state.ReadX(1) != 0x1008) return 35;
    }

    std::cout << "LDR post-indexado con offset positivo: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 36;

        CPUState state;
        state.WriteX(1, 0x1000);
        state.WriteX(2, 0xAABBCCDDEEFF0011ULL);

        auto store = ARM64Decoder::Decode(
            EncodeIndexed(false, 8, 16, 3, 1, 2)
        );

        if (!ARM64Interpreter::Execute(state, store, memory)) return 37;

        std::uint64_t value = 0;
        if (!memory.Read64(0x1010, value)) return 38;
        if (value != 0xAABBCCDDEEFF0011ULL) return 39;
        if (state.ReadX(1) != 0x1010) return 40;
    }

    std::cout << "STR pre-indexado con offset positivo: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 41;

        CPUState state;
        state.WriteX(1, 0x1010);
        state.WriteX(2, 0x123456789ABCDEF0ULL);

        auto store = ARM64Decoder::Decode(
            EncodeIndexed(false, 8, -8, 1, 1, 2)
        );

        if (!ARM64Interpreter::Execute(state, store, memory)) return 42;

        std::uint64_t value = 0;
        if (!memory.Read64(0x1010, value)) return 43;
        if (value != 0x123456789ABCDEF0ULL) return 44;
        if (state.ReadX(1) != 0x1008) return 45;
    }

    std::cout << "STR post-indexado con offset negativo: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 46;

        CPUState state;
        state.SetStackPointer(0x1010);

        if (!memory.Write32(0x100C, 0xDEADBEEF)) return 47;

        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 4, -4, 3, 31, 5)
        );

        if (!ARM64Interpreter::Execute(state, load, memory)) return 48;
        if (state.ReadW(5) != 0xDEADBEEF) return 49;
        if (state.StackPointer() != 0x100C) return 50;
    }

    std::cout << "SP como base con writeback: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 51;

        CPUState state;
        state.WriteX(1, 0x1FFF);
        state.WriteX(3, 0xAABBCCDD);

        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 4, 1, 3, 1, 3)
        );

        if (ARM64Interpreter::Execute(state, load, memory)) return 52;
        if (state.ReadX(1) != 0x1FFF) return 53;
        if (state.ReadX(3) != 0xAABBCCDD) return 54;
    }

    std::cout << "Fallo pre-indexado sin modificar registros: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 55;

        CPUState state;
        state.WriteX(1, 0x2000);
        state.WriteX(3, 0xAABBCCDD);

        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 4, -1, 1, 1, 3)
        );

        if (ARM64Interpreter::Execute(state, load, memory)) return 56;
        if (state.ReadX(1) != 0x2000) return 57;
        if (state.ReadX(3) != 0xAABBCCDD) return 58;
    }

    std::cout << "Fallo post-indexado sin modificar registros: OK\n";

    {
        CPUState state;
        state.WriteX(1, 0);
        state.WriteX(3, 0xCAFEBABE);

        MemoryManager memory;
        if (!Setup(memory)) return 59;

        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 4, -1, 3, 1, 3)
        );

        if (ARM64Interpreter::Execute(state, load, memory)) return 60;
        if (state.ReadX(1) != 0) return 61;
        if (state.ReadX(3) != 0xCAFEBABE) return 62;
    }

    std::cout << "Rechazo de underflow en dirección indexada: OK\n";

    {
        auto overlap_load = ARM64Decoder::Decode(
            EncodeIndexed(true, 8, 8, 3, 1, 1)
        );
        auto overlap_store = ARM64Decoder::Decode(
            EncodeIndexed(false, 8, 8, 3, 1, 1)
        );

        if (overlap_load.IsValid()) return 63;
        if (overlap_store.IsValid()) return 64;
    }

    std::cout << "Rechazo de solapamiento base/dato: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 65;

        CPUState state;
        state.WriteX(1, 0x1000);
        state.WriteX(2, 0xAABBCCDD);

        // STUR W2, [X1, #3]: el desplazamiento es de 3 bytes.
        auto store = ARM64Decoder::Decode(
            EncodeIndexed(false, 4, 3, 0, 1, 2));
        if (!store.IsValid()) return 66;
        if (!ARM64Interpreter::Execute(state, store, memory)) return 67;

        std::uint32_t value = 0;
        if (!memory.Read32(0x1003, value) || value != 0xAABBCCDD) return 68;
        if (state.ReadX(1) != 0x1000) return 69;

        // LDUR W3, [X1, #3]
        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 4, 3, 0, 1, 3));
        if (!ARM64Interpreter::Execute(state, load, memory)) return 70;
        if (state.ReadW(3) != 0xAABBCCDD) return 71;
        if (state.ReadX(1) != 0x1000) return 72;
    }

    std::cout << "LDUR/STUR: offset positivo en bytes y sin writeback: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 73;

        CPUState state;
        state.WriteX(1, 0x1010);

        if (!memory.Write64(0x1008, 0x1122334455667788ULL)) return 74;

        // LDUR X3, [X1, #-8]
        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 8, -8, 0, 1, 3));
        if (!ARM64Interpreter::Execute(state, load, memory)) return 75;
        if (state.ReadX(3) != 0x1122334455667788ULL) return 76;
        if (state.ReadX(1) != 0x1010) return 77;
    }

    std::cout << "LDUR: offset negativo y base sin modificar: OK\n";

    {
        MemoryManager memory;
        if (!Setup(memory)) return 78;

        CPUState state;
        state.WriteX(1, 0x1000);

        if (!memory.Write64(0x1000, 0x8877665544332211ULL)) return 79;

        // LDUR X1, [X1]: Rn == Rt es válido sin writeback.
        auto load = ARM64Decoder::Decode(
            EncodeIndexed(true, 8, 0, 0, 1, 1));
        if (!load.IsValid()) return 80;
        if (!ARM64Interpreter::Execute(state, load, memory)) return 81;
        if (state.ReadX(1) != 0x8877665544332211ULL) return 82;
    }

    std::cout << "LDUR: solapamiento base/destino sin writeback: OK\n";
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
