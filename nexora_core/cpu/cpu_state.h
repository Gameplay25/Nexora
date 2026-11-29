#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Nexora::CPU {

struct ProcessorFlags {
    bool negative = false;
    bool zero = false;
    bool carry = false;
    bool overflow = false;
};

class CPUState {
public:
    static constexpr std::size_t GeneralRegisterCount = 31;

    CPUState() = default;

    std::uint64_t ReadX(std::size_t index) const;
    bool WriteX(std::size_t index, std::uint64_t value);

    std::uint32_t ReadW(std::size_t index) const;
    bool WriteW(std::size_t index, std::uint32_t value);

    std::uint64_t StackPointer() const;
    void SetStackPointer(std::uint64_t value);

    std::uint64_t ProgramCounter() const;
    void SetProgramCounter(std::uint64_t value);

    const ProcessorFlags& Flags() const;
    void SetFlags(const ProcessorFlags& flags);

    void Reset();

private:
    std::array<std::uint64_t, GeneralRegisterCount> registers_{};

    std::uint64_t stack_pointer_ = 0;
    std::uint64_t program_counter_ = 0;

    ProcessorFlags flags_{};
};

}
