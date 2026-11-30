#pragma once

#include <cstddef>
#include <cstdint>

namespace Nexora::CPU {

enum class NceExecutableMemoryStatus : std::uint8_t {
    Success,
    AlreadyAllocated,
    InvalidSize,
    AllocationFailed,
    NotAllocated,
    NotWritable,
    InvalidRange,
    NullSource,
    EmptyCode,
    AlreadySealed,
    ProtectionFailed,
    ReleaseFailed
};

class NceExecutableMemory {
public:
    NceExecutableMemory() = default;
    ~NceExecutableMemory();

    NceExecutableMemory(const NceExecutableMemory&) = delete;
    NceExecutableMemory& operator=(const NceExecutableMemory&) = delete;

    bool Allocate(std::size_t requested_capacity);

    bool Write(
        std::size_t offset,
        const void* source,
        std::size_t length
    );

    bool Seal();

    void Release();

    bool IsAllocated() const;
    bool IsWritable() const;
    bool IsExecutable() const;

    std::size_t Capacity() const;
    std::size_t UsedSize() const;
    std::size_t MappedSize() const;
    void* ExecutableAddress() const;

    NceExecutableMemoryStatus LastStatus() const;
    int LastSystemError() const;

private:
    void SetFailure(
        NceExecutableMemoryStatus status,
        int system_error = 0
    );

    std::uint8_t* memory_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t mapped_size_ = 0;
    std::size_t used_size_ = 0;

    bool executable_ = false;

    NceExecutableMemoryStatus last_status_ =
        NceExecutableMemoryStatus::Success;

    int last_system_error_ = 0;
};

}
