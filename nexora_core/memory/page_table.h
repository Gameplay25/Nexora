#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Nexora::Memory {

constexpr std::uint64_t PageSize = 4096;
constexpr std::uint64_t PageOffsetMask = PageSize - 1;
constexpr std::size_t PageTableEntries = 512;

using PageTableId = std::uint32_t;

constexpr PageTableId InvalidPageTableId = 0;

enum class PageTableLevel : std::uint8_t {
    Level0 = 0,
    Level1,
    Level2,
    Level3
};

struct PageTableIndices {
    std::uint16_t level0 = 0;
    std::uint16_t level1 = 0;
    std::uint16_t level2 = 0;
    std::uint16_t level3 = 0;
    std::uint16_t offset = 0;
};

struct PageTableEntry {
    std::uint64_t physical_address = 0;
    PageTableId next_table = InvalidPageTableId;

    bool valid = false;
    bool is_table = false;
    bool readable = false;
    bool writable = false;
    bool executable = false;
};

struct PageTable {
    std::array<PageTableEntry, PageTableEntries> entries{};
    PageTableLevel level = PageTableLevel::Level0;
};

class PageTableManager {
public:
    explicit PageTableManager(
        std::uint8_t physical_address_bits = 48
    );

    PageTableId CreateTable(PageTableLevel level);

    PageTable* GetTable(PageTableId id);
    const PageTable* GetTable(PageTableId id) const;

    bool LinkTable(
        PageTableId parent,
        std::size_t entry_index,
        PageTableId child,
        bool readable = true,
        bool writable = true,
        bool executable = true
    );

    bool MapPage(
        PageTableId table,
        std::size_t entry_index,
        std::uint64_t physical_address,
        bool readable,
        bool writable,
        bool executable
    );

    bool Translate(
        std::uint64_t virtual_address,
        std::uint64_t& physical_address,
        bool write = false,
        bool execute = false
    ) const;

    std::size_t TableCount() const;

    PageTableId RootTable() const;

private:
    std::vector<PageTable> tables_;
    PageTableId root_table_ = InvalidPageTableId;

    std::uint8_t physical_address_bits_;
    bool valid_configuration_;
};

PageTableIndices DecodePageAddress(
    std::uint64_t virtual_address
);

}
