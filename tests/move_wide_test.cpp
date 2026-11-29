#include <cstdint>
#include <iostream>

#include "cpu/interpreter.h"

using namespace Nexora::CPU;

std::uint32_t EncodeMoveWide(
    bool is_64_bit,
    std::uint8_t operation,
    std::uint8_t hw,
    std::uint16_t immediate,
    std::uint8_t rd
) {
    return (is_64_bit ? 0x80000000U : 0U)
        | (static_cast<std::uint32_t>(operation) << 29)
        | 0x12800000U
        | (static_cast<std::uint32_t>(hw) << 21)
        | (static_cast<std::uint32_t>(immediate) << 5)
        | (rd & 0x1FU);
}

bool CheckExecution(
    bool is_64_bit,
    std::uint8_t operation,
    std::uint8_t hw,
    std::uint16_t immediate,
    std::uint8_t rd,
    std::uint64_t initial_value,
    std::uint64_t expected
) {
    CPUState state;
    const ProcessorFlags initial_flags{true, false, true, true};

    state.SetProgramCounter(0x12345678ULL);
    state.SetStackPointer(0xABCDEF00ULL);
    state.WriteX(0, initial_value);
    if (rd != 31) {
        state.WriteX(rd, initial_value);
    }
    state.SetFlags(initial_flags);

    const auto opcode = EncodeMoveWide(
        is_64_bit, operation, hw, immediate, rd
    );

    const auto instruction = ARM64Decoder::Decode(opcode);

    if (!instruction.IsValid()
        || instruction.type != InstructionType::MoveWideImmediate
        || instruction.is_64_bit != is_64_bit
        || instruction.move_wide_operation != operation
        || instruction.shift_amount != hw * 16
        || instruction.immediate != immediate
        || instruction.rd != rd) {
        std::cerr << "Decodificacion Move Wide incorrecta\n";
        return false;
    }

    if (!ARM64Interpreter::Execute(state, instruction)) {
        std::cerr << "Fallo de ejecucion Move Wide\n";
        return false;
    }

    if (state.ProgramCounter() != 0x12345678ULL) {
        std::cerr << "El PC fue modificado\n";
        return false;
    }

    if (rd == 31) {
        if (state.StackPointer() != 0xABCDEF00ULL
            || state.ReadX(0) != initial_value) {
            std::cerr << "XZR modifico un registro o SP\n";
            return false;
        }
    } else if (state.ReadX(rd) != expected) {
        std::cerr << "Resultado Move Wide incorrecto: X"
                  << static_cast<unsigned>(rd)
                  << " esperado=0x" << std::hex << expected
                  << " obtenido=0x" << state.ReadX(rd) << "\n";
        return false;
    }

    const auto flags = state.Flags();

    if (flags.negative != initial_flags.negative
        || flags.zero != initial_flags.zero
        || flags.carry != initial_flags.carry
        || flags.overflow != initial_flags.overflow) {
        std::cerr << "NZCV modificadas\n";
        return false;
    }

    return true;
}

bool CheckInvalid(std::uint32_t opcode) {
    const auto instruction = ARM64Decoder::Decode(opcode);

    if (instruction.IsValid()) {
        std::cerr << "Se acepto una codificacion reservada\n";
        return false;
    }

    return true;
}

int main() {
    if (!CheckExecution(
        true, 2, 0, 0x1234, 1, 0, 0x1234ULL
    )) return 1;
    std::cout << "MOVZ X: inmediato y limpieza: OK\n";

    if (!CheckExecution(
        true, 0, 0, 0x1234, 2, 0, ~0x1234ULL
    )) return 2;
    std::cout << "MOVN X: complemento: OK\n";

    if (!CheckExecution(
        true, 2, 2, 0xABCD, 3, 0, 0xABCD00000000ULL
    )) return 3;
    std::cout << "MOVZ X: desplazamiento de 32 bits: OK\n";

    if (!CheckExecution(
        true, 3, 1, 0x5678, 4,
        0x1122334455667788ULL,
        0x1122334456787788ULL
    )) return 4;
    std::cout << "MOVK X: preservacion de bloques: OK\n";

    if (!CheckExecution(
        false, 2, 1, 0x1234, 5,
        0xFFFFFFFFFFFFFFFFULL,
        0x12340000ULL
    )) return 5;
    std::cout << "MOVZ W: limpieza de 32 bits: OK\n";

    if (!CheckExecution(
        false, 0, 1, 0x1234, 6, 0,
        0xEDCBFFFFULL
    )) return 6;
    std::cout << "MOVN W: complemento de 32 bits: OK\n";

    if (!CheckExecution(
        false, 3, 1, 0xABCD, 7,
        0x0000000012345678ULL,
        0xABCD5678ULL
    )) return 7;
    std::cout << "MOVK W: preservacion y limpieza superior: OK\n";

    if (!CheckExecution(
        true, 2, 0, 0xFFFF, 31, 0x55555555ULL, 0
    )) return 8;
    std::cout << "Destino XZR y preservacion de SP: OK\n";

    if (!CheckInvalid(EncodeMoveWide(true, 1, 0, 0x1234, 0)))
        return 9;
    if (!CheckInvalid(EncodeMoveWide(false, 2, 2, 0x1234, 0)))
        return 10;
    std::cout << "Rechazo de codificaciones reservadas: OK\n";

    std::cout << "Preservacion de NZCV: OK\n";
    std::cout << "NEXORA MOVE WIDE: todas las pruebas superadas\n";

    return 0;
}
