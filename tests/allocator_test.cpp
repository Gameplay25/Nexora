#include <iostream>
#include <cstdint>

#include "memory/memory_allocator.h"

int main() {
    using namespace Nexora::Memory;

    MemoryAllocator allocator(0x1000, 0x1000);

    std::uint64_t first = 0;
    std::uint64_t second = 0;
    std::uint64_t third = 0;
    std::uint64_t fourth = 0;

    if (!allocator.Allocate(0x100, 0x100, first) ||
        first != 0x1000)
        return 1;

    if (!allocator.Allocate(0x100, 0x100, second) ||
        second != 0x1100)
        return 1;

    if (first + 0x100 > second)
        return 1;

    if (!allocator.Free(first))
        return 1;

    if (!allocator.Allocate(0x80, 0x80, third) ||
        third != 0x1000)
        return 1;

    if (!allocator.Allocate(0x80, 0x80, fourth) ||
        fourth != 0x1080)
        return 1;

    if (allocator.UsedMemory() != 0x200 ||
        allocator.FreeMemory() != 0xE00)
        return 1;

    if (allocator.Free(0x9999))
        return 1;

    std::cout << "NEXORA ALLOCATOR: todas las pruebas superadas\n";
    return 0;
}
