#include <iostream>

#include "cpu/interpreter.h"

int main() {
    using namespace Nexora::CPU;

    CPUState state;

    // AND X0, X1, X2
    state.WriteX(1, 0xF0F0);
    state.WriteX(2, 0x0FF0);

    auto and_instruction = ARM64Decoder::Decode(0x8A020020U);

    if (!ARM64Interpreter::Execute(state, and_instruction)) return 1;
    if (state.ReadX(0) != 0x00F0) return 2;

    std::cout << "AND: OK\n";

    // ORR X3, X4, X5
    state.WriteX(4, 0xF000);
    state.WriteX(5, 0x00F0);

    auto orr_instruction = ARM64Decoder::Decode(0xAA050083U);

    if (!ARM64Interpreter::Execute(state, orr_instruction)) return 3;
    if (state.ReadX(3) != 0xF0F0) return 4;

    std::cout << "ORR: OK\n";

    // EOR W6, W7, W8
    state.WriteW(7, 0xAAAA);
    state.WriteW(8, 0x0FF0);

    auto eor_instruction = ARM64Decoder::Decode(0x4A0800E6U);

    if (!ARM64Interpreter::Execute(state, eor_instruction)) return 5;
    if (state.ReadW(6) != (0xAAAAU ^ 0x0FF0U)) return 6;

    std::cout << "EOR: OK\n";

    // ANDS X9, X10, X11
    state.WriteX(10, 0);
    state.WriteX(11, UINT64_MAX);

    auto ands_instruction = ARM64Decoder::Decode(0xEA0B0149U);

    if (!ARM64Interpreter::Execute(state, ands_instruction)) return 7;
    if (state.ReadX(9) != 0) return 8;

    const auto flags = state.Flags();

    if (!flags.zero || flags.negative ||
        flags.carry || flags.overflow) return 9;

    std::cout << "ANDS y banderas NZCV: OK\n";

    // MOV X12, X13
    state.WriteX(13, 0x123456789ABCDEF0ULL);

    auto mov_instruction = ARM64Decoder::Decode(0xAA0D03ECU);

    if (!ARM64Interpreter::Execute(state, mov_instruction)) return 10;
    if (state.ReadX(12) != 0x123456789ABCDEF0ULL) return 11;

    std::cout << "MOV alias: OK\n";

    std::cout << "NEXORA LOGICAL OPERATIONS: todas las pruebas superadas\n";

    return 0;
}
