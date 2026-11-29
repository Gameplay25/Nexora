#include <cstdint>
#include <iostream>
#include <limits>

#include "cpu/interpreter.h"

int main() {
    using namespace Nexora::CPU;

    CPUState state;

    // CMP X1, #5  (SUBS XZR, X1, #5)
    state.WriteX(1, 10);

    auto cmp_imm = ARM64Decoder::Decode(0xF100143FU);

    if (!ARM64Interpreter::Execute(state, cmp_imm)) return 1;

    auto flags = state.Flags();

    if (!flags.carry || flags.zero ||
        flags.negative || flags.overflow) return 2;

    if (state.ReadX(1) != 10) return 3;

    std::cout << "CMP inmediato: OK\n";

    // CMN X1, #5  (ADDS XZR, X1, #5)
    state.WriteX(1, 10);

    auto cmn_imm = ARM64Decoder::Decode(0xB100143FU);

    if (!ARM64Interpreter::Execute(state, cmn_imm)) return 4;

    flags = state.Flags();

    if (flags.zero || flags.negative ||
        flags.carry || flags.overflow) return 5;

    if (state.ReadX(1) != 10) return 6;

    std::cout << "CMN inmediato: OK\n";

    // CMP X1, X2  (SUBS XZR, X1, X2)
    state.WriteX(1, 42);
    state.WriteX(2, 42);

    auto cmp_reg = ARM64Decoder::Decode(0xEB02003FU);

    if (!ARM64Interpreter::Execute(state, cmp_reg)) return 7;

    flags = state.Flags();

    if (!flags.zero || !flags.carry ||
        flags.negative || flags.overflow) return 8;

    std::cout << "CMP entre registros: OK\n";

    // CMN X1, X2  (ADDS XZR, X1, X2)
    state.WriteX(1, UINT64_MAX);
    state.WriteX(2, 1);

    auto cmn_reg = ARM64Decoder::Decode(0xAB02003FU);

    if (!ARM64Interpreter::Execute(state, cmn_reg)) return 9;

    flags = state.Flags();

    if (!flags.zero || !flags.carry ||
        flags.negative || flags.overflow) return 10;

    std::cout << "CMN entre registros y acarreo: OK\n";

    std::cout << "NEXORA COMPARE: todas las pruebas superadas\n";

    return 0;
}
