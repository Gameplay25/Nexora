#include <cstdint>
#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

std::uint32_t EncodeAddress(
    bool page_relative,
    std::int32_t immediate,
    std::uint8_t rd
) {
    const std::uint32_t base =
        page_relative ? 0x90000000U : 0x10000000U;

    const std::uint32_t imm =
        static_cast<std::uint32_t>(immediate) & 0x1FFFFFU;

    return base |
        ((imm & 0x3U) << 29) |
        (((imm >> 2) & 0x7FFFFU) << 5) |
        (rd & 0x1FU);
}

bool CheckExecution(
    bool page_relative,
    std::int32_t immediate,
    std::uint64_t pc,
    std::uint8_t rd,
    std::uint64_t expected
) {
    CPUState state;

    const ProcessorFlags initial_flags{true, false, true, true};

    state.SetProgramCounter(pc);
    state.SetStackPointer(0xABCDEF00ULL);
    state.WriteX(0, 0x55555555ULL);
    state.SetFlags(initial_flags);

    const auto opcode = EncodeAddress(page_relative, immediate, rd);
    const auto instruction = ARM64Decoder::Decode(opcode);

    if (!instruction.IsValid() ||
        instruction.type != InstructionType::AddressGeneration ||
        instruction.page_relative != page_relative) {
        std::cerr << "Decodificacion ADR/ADRP incorrecta\n";
        return false;
    }

    if (!ARM64Interpreter::Execute(state, instruction)) {
        std::cerr << "Fallo de ejecucion ADR/ADRP\n";
        return false;
    }

    if (state.ProgramCounter() != pc) {
        std::cerr << "El PC fue modificado\n";
        return false;
    }

    if (rd == 31) {
        if (state.StackPointer() != 0xABCDEF00ULL ||
            state.ReadX(0) != 0x55555555ULL) {
            std::cerr << "XZR modifico un registro o SP\n";
            return false;
        }
    } else if (state.ReadX(rd) != expected) {
        std::cerr << "Direccion calculada incorrectamente\n";
        return false;
    }

    const auto flags = state.Flags();

    if (flags.negative != initial_flags.negative ||
        flags.zero != initial_flags.zero ||
        flags.carry != initial_flags.carry ||
        flags.overflow != initial_flags.overflow) {
        std::cerr << "NZCV modificadas\n";
        return false;
    }

    return true;
}

bool CheckDecodedOffset(
    bool page_relative,
    std::int32_t immediate,
    std::int64_t expected
) {
    const auto instruction = ARM64Decoder::Decode(
        EncodeAddress(page_relative, immediate, 0)
    );

    if (!instruction.IsValid() ||
        instruction.address_offset != expected) {
        std::cerr << "Desplazamiento decodificado incorrectamente\n";
        return false;
    }

    return true;
}

int main() {
    if (!CheckExecution(
        false, 0, 0x12345678ULL, 0, 0x12345678ULL
    )) return 1;

    std::cout << "ADR desplazamiento cero: OK\n";

    if (!CheckExecution(
        false, 0x12345, 0x10000000ULL, 1, 0x10012345ULL
    )) return 2;

    std::cout << "ADR desplazamiento positivo: OK\n";

    if (!CheckExecution(
        false, -0x12345, 0x10000000ULL, 2, 0x0FFEDCBBULL
    )) return 3;

    std::cout << "ADR desplazamiento negativo: OK\n";

    if (!CheckDecodedOffset(false, 0xFFFFF, 0xFFFFFLL))
        return 4;

    if (!CheckDecodedOffset(false, -0x100000, -0x100000LL))
        return 5;

    std::cout << "ADR limites de inmediato de 21 bits: OK\n";

    if (!CheckExecution(
        true, 0, 0x12345ABCULL, 1, 0x12345000ULL
    )) return 6;

    std::cout << "ADRP alineacion de pagina: OK\n";

    if (!CheckExecution(
        true, 2, 0x12345ABCULL, 2, 0x12347000ULL
    )) return 7;

    std::cout << "ADRP desplazamiento positivo: OK\n";

    if (!CheckExecution(
        true, -2, 0x12345ABCULL, 3, 0x12343000ULL
    )) return 8;

    std::cout << "ADRP desplazamiento negativo: OK\n";

    if (!CheckDecodedOffset(true, 2, 8192LL))
        return 9;

    if (!CheckDecodedOffset(true, -2, -8192LL))
        return 10;

    std::cout << "ADRP desplazamiento en bytes: OK\n";

    if (!CheckExecution(
        false, 0x1234, 0x10000000ULL, 31, 0
    )) return 11;

    if (!CheckExecution(
        true, 2, 0x12345ABCULL, 31, 0
    )) return 12;

    std::cout << "Destino XZR y preservacion de SP: OK\n";
    std::cout << "Preservacion de NZCV: OK\n";
    std::cout << "NEXORA ADR/ADRP: todas las pruebas superadas\n";

    return 0;
}
