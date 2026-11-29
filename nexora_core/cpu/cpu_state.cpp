#include "cpu_state.h"

namespace Nexora::CPU {

std::uint64_t CPUState::ReadX(std::size_t index) const {
    if (index >= GeneralRegisterCount) {
        return 0;
    }

    return registers_[index];
}

bool CPUState::WriteX(std::size_t index, std::uint64_t value) {
    if (index >= GeneralRegisterCount) {
        return false;
    }

    registers_[index] = value;
    return true;
}

std::uint32_t CPUState::ReadW(std::size_t index) const {
    return static_cast<std::uint32_t>(ReadX(index));
}

bool CPUState::WriteW(std::size_t index, std::uint32_t value) {
    return WriteX(index, static_cast<std::uint64_t>(value));
}

std::uint64_t CPUState::StackPointer() const {
    return stack_pointer_;
}

void CPUState::SetStackPointer(std::uint64_t value) {
    stack_pointer_ = value;
}

std::uint64_t CPUState::ProgramCounter() const {
    return program_counter_;
}

void CPUState::SetProgramCounter(std::uint64_t value) {
    program_counter_ = value;
}

const ProcessorFlags& CPUState::Flags() const {
    return flags_;
}

void CPUState::SetFlags(const ProcessorFlags& flags) {
    flags_ = flags;
}

void CPUState::Reset() {
    registers_.fill(0);
    stack_pointer_ = 0;
    program_counter_ = 0;
    flags_ = {};
}

}
