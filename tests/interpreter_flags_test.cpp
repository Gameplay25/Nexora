#include <cstdint>
#include <iostream>
#include <limits>

#include "cpu/interpreter.h"

int main() {
    using namespace Nexora::CPU;

    CPUState state;

    // ADDS X0, X1, #1: desbordamiento de unsigned
    state.WriteX(1, UINT64_MAX);

    auto add_carry = ARM64Decoder::Decode(0xB1000420U);

    if (!ARM64Interpreter::Execute(state, add_carry)) return 1;
    if (state.ReadX(0) != 0) return 2;

    auto flags = state.Flags();

    if (!flags.zero || !flags.carry ||
        flags.negative || flags.overflow) return 3;

    std::cout << "ADDS 64 bits y bandera C: OK\n";

    // ADDS W4, W5, #1: overflow signed
    state.WriteW(5, 0x7FFFFFFFU);

    auto add_overflow = ARM64Decoder::Decode(0x310004A4U);

    if (!ARM64Interpreter::Execute(state, add_overflow)) return 4;
    if (state.ReadW(4) != 0x80000000U) return 5;

    flags = state.Flags();

    if (flags.zero || flags.carry ||
        !flags.negative || !flags.overflow) return 6;

    std::cout << "ADDS 32 bits y bandera V: OK\n";

    // ADD X4, X5, X6, LSL #2
    state.WriteX(5, 10);
    state.WriteX(6, 3);

    auto shifted_add = ARM64Decoder::Decode(0x8B0608A4U);

    if (!ARM64Interpreter::Execute(state, shifted_add)) return 7;
    if (state.ReadX(4) != 22) return 8;

    std::cout << "ADD con desplazamiento LSL: OK\n";

    std::cout << "NEXORA INTERPRETER FLAGS: todas las pruebas superadas\n";

    return 0;
}
