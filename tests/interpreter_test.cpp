#include <iostream>

#include "cpu/interpreter.h"

int main() {
    using namespace Nexora::CPU;

    CPUState state;

    // ADD X0, X1, #5
    state.WriteX(1, 10);

    auto add = ARM64Decoder::Decode(0x91001420U);

    if (!ARM64Interpreter::Execute(state, add)) return 1;
    if (state.ReadX(0) != 15) return 2;

    std::cout << "Ejecucion ADD inmediato: OK\n";

    // SUB W2, W3, #7
    state.WriteX(3, 20);

    auto sub = ARM64Decoder::Decode(0x51001C62U);

    if (!ARM64Interpreter::Execute(state, sub)) return 3;
    if (state.ReadW(2) != 13) return 4;

    std::cout << "Ejecucion SUB inmediato de 32 bits: OK\n";

    // ADD X4, X5, X6
    state.WriteX(5, 100);
    state.WriteX(6, 200);

    auto add_register = ARM64Decoder::Decode(0x8B0600A4U);

    if (!ARM64Interpreter::Execute(state, add_register)) return 5;
    if (state.ReadX(4) != 300) return 6;

    std::cout << "Ejecucion ADD entre registros: OK\n";

    // MOV X10, X11
    state.WriteX(11, 0x123456789ABCDEF0ULL);

    auto move = ARM64Decoder::Decode(0xAA0B03EAU);

    if (!ARM64Interpreter::Execute(state, move)) return 7;
    if (state.ReadX(10) != 0x123456789ABCDEF0ULL) return 8;

    std::cout << "Ejecucion MOV: OK\n";

    // Instruccion desconocida
    auto invalid = ARM64Decoder::Decode(0xFFFFFFFFU);

    if (ARM64Interpreter::Execute(state, invalid)) return 9;

    std::cout << "Rechazo de instruccion invalida: OK\n";
    std::cout << "NEXORA ARM64 INTERPRETER: todas las pruebas superadas\n";

    return 0;
}
