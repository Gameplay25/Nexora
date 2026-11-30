#include "nce_executable_memory.h"

#include <cerrno>
#include <cstring>
#include <limits>
#include <sys/mman.h>
#include <unistd.h>

namespace Nexora::CPU {

NceExecutableMemory::~NceExecutableMemory() {
    Release();
}

void NceExecutableMemory::SetFailure(
    NceExecutableMemoryStatus status,
    int system_error
) {
    last_status_ = status;
    last_system_error_ = system_error;
}

bool NceExecutableMemory::Allocate(
    std::size_t requested_capacity
) {
    if (memory_ != nullptr) {
        SetFailure(NceExecutableMemoryStatus::AlreadyAllocated);
        return false;
    }

    if (requested_capacity == 0) {
        SetFailure(NceExecutableMemoryStatus::InvalidSize);
        return false;
    }

    const long page_size_result = sysconf(_SC_PAGESIZE);

    if (page_size_result <= 0) {
        SetFailure(
            NceExecutableMemoryStatus::AllocationFailed,
            errno
        );
        return false;
    }

    const std::size_t page_size =
        static_cast<std::size_t>(page_size_result);

    if (requested_capacity >
        std::numeric_limits<std::size_t>::max() - (page_size - 1)) {
        SetFailure(NceExecutableMemoryStatus::InvalidSize);
        return false;
    }

    const std::size_t mapped_size =
        ((requested_capacity + page_size - 1) / page_size) *
        page_size;

    void* allocation = mmap(
        nullptr,
        mapped_size,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );

    if (allocation == MAP_FAILED) {
        const int error = errno;
        SetFailure(
            NceExecutableMemoryStatus::AllocationFailed,
            error
        );
        return false;
    }

    memory_ = static_cast<std::uint8_t*>(allocation);
    capacity_ = requested_capacity;
    mapped_size_ = mapped_size;
    used_size_ = 0;
    executable_ = false;

    SetFailure(NceExecutableMemoryStatus::Success);
    return true;
}

bool NceExecutableMemory::Write(
    std::size_t offset,
    const void* source,
    std::size_t length
) {
    if (memory_ == nullptr) {
        SetFailure(NceExecutableMemoryStatus::NotAllocated);
        return false;
    }

    if (executable_) {
        SetFailure(NceExecutableMemoryStatus::NotWritable);
        return false;
    }

    if (offset > capacity_ || length > capacity_ - offset) {
        SetFailure(NceExecutableMemoryStatus::InvalidRange);
        return false;
    }

    if (length == 0) {
        SetFailure(NceExecutableMemoryStatus::Success);
        return true;
    }

    if (source == nullptr) {
        SetFailure(NceExecutableMemoryStatus::NullSource);
        return false;
    }

    std::memcpy(memory_ + offset, source, length);

    const std::size_t written_end = offset + length;

    if (written_end > used_size_) {
        used_size_ = written_end;
    }

    SetFailure(NceExecutableMemoryStatus::Success);
    return true;
}

bool NceExecutableMemory::Seal() {
    if (memory_ == nullptr) {
        SetFailure(NceExecutableMemoryStatus::NotAllocated);
        return false;
    }

    if (executable_) {
        SetFailure(NceExecutableMemoryStatus::AlreadySealed);
        return false;
    }

    if (used_size_ == 0) {
        SetFailure(NceExecutableMemoryStatus::EmptyCode);
        return false;
    }

    // Sincroniza las instrucciones escritas antes de habilitar ejecución.
    __builtin___clear_cache(
        reinterpret_cast<char*>(memory_),
        reinterpret_cast<char*>(memory_ + used_size_)
    );

    // La página deja de ser escribible antes de ser ejecutable.
    if (mprotect(
        memory_,
        mapped_size_,
        PROT_READ | PROT_EXEC
    ) != 0) {
        const int error = errno;
        SetFailure(
            NceExecutableMemoryStatus::ProtectionFailed,
            error
        );
        return false;
    }

    executable_ = true;
    SetFailure(NceExecutableMemoryStatus::Success);
    return true;
}

void NceExecutableMemory::Release() {
    if (memory_ == nullptr) {
        return;
    }

    if (munmap(memory_, mapped_size_) != 0) {
        const int error = errno;
        SetFailure(
            NceExecutableMemoryStatus::ReleaseFailed,
            error
        );
        return;
    }

    memory_ = nullptr;
    capacity_ = 0;
    mapped_size_ = 0;
    used_size_ = 0;
    executable_ = false;

    SetFailure(NceExecutableMemoryStatus::Success);
}

bool NceExecutableMemory::IsAllocated() const {
    return memory_ != nullptr;
}

bool NceExecutableMemory::IsWritable() const {
    return memory_ != nullptr && !executable_;
}

bool NceExecutableMemory::IsExecutable() const {
    return memory_ != nullptr && executable_;
}

std::size_t NceExecutableMemory::Capacity() const {
    return capacity_;
}

std::size_t NceExecutableMemory::UsedSize() const {
    return used_size_;
}

std::size_t NceExecutableMemory::MappedSize() const {
    return mapped_size_;
}

void* NceExecutableMemory::ExecutableAddress() const {
    return executable_ ? memory_ : nullptr;
}

NceExecutableMemoryStatus NceExecutableMemory::LastStatus() const {
    return last_status_;
}

int NceExecutableMemory::LastSystemError() const {
    return last_system_error_;
}

}
