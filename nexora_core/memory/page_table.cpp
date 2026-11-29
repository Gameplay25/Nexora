#include "page_table.h"

#include <limits>

namespace Nexora::Memory {

PageTableManager::PageTableManager(
    std::uint8_t physical_address_bits
)
    : physical_address_bits_(physical_address_bits),
      valid_configuration_(
          physical_address_bits >= 32 &&
          physical_address_bits <= 52
      ) {
    root_table_ = CreateTable(PageTableLevel::Level0);
}

PageTableId PageTableManager::CreateTable(PageTableLevel level) {
    if (tables_.size() >=
        std::numeric_limits<PageTableId>::max()) {
        return InvalidPageTableId;
    }

    tables_.emplace_back();
    tables_.back().level = level;

    return static_cast<PageTableId>(tables_.size());
}

PageTable* PageTableManager::GetTable(PageTableId id) {
    if (id == InvalidPageTableId || id > tables_.size()) {
        return nullptr;
    }

    return &tables_[id - 1];
}

const PageTable* PageTableManager::GetTable(PageTableId id) const {
    if (id == InvalidPageTableId || id > tables_.size()) {
        return nullptr;
    }

    return &tables_[id - 1];
}

bool PageTableManager::LinkTable(
    PageTableId parent,
    std::size_t entry_index,
    PageTableId child,
    bool readable,
    bool writable,
    bool executable
) {
    PageTable* parent_table = GetTable(parent);
    PageTable* child_table = GetTable(child);

    if (parent_table == nullptr ||
        child_table == nullptr ||
        parent == child ||
        entry_index >= PageTableEntries ||
        parent_table->level == PageTableLevel::Level3) {
        return false;
    }

    const auto expected_level =
        static_cast<std::uint8_t>(parent_table->level) + 1;

    if (static_cast<std::uint8_t>(child_table->level) !=
        expected_level) {
        return false;
    }

    auto& entry = parent_table->entries[entry_index];

    if (entry.valid) {
        return false;
    }

    entry.next_table = child;
    entry.is_table = true;
    entry.valid = true;
    entry.readable = readable;
    entry.writable = writable;
    entry.executable = executable;

    return true;
}

bool PageTableManager::MapPage(
    PageTableId table_id,
    std::size_t entry_index,
    std::uint64_t physical_address,
    bool readable,
    bool writable,
    bool executable
) {
    PageTable* table = GetTable(table_id);

    if (!valid_configuration_ ||
        table == nullptr ||
        table->level != PageTableLevel::Level3 ||
        entry_index >= PageTableEntries ||
        (physical_address & PageOffsetMask) != 0 ||
        (!readable && !writable && !executable)) {
        return false;
    }

    const std::uint64_t physical_limit =
        1ULL << physical_address_bits_;

    if (physical_address > physical_limit - PageSize) {
        return false;
    }

    auto& entry = table->entries[entry_index];

    if (entry.valid) {
        return false;
    }

    entry.physical_address = physical_address;
    entry.next_table = InvalidPageTableId;
    entry.valid = true;
    entry.is_table = false;
    entry.readable = readable;
    entry.writable = writable;
    entry.executable = executable;

    return true;
}

bool PageTableManager::Translate(
    std::uint64_t virtual_address,
    std::uint64_t& physical_address,
    bool write,
    bool execute
) const {
    if (!valid_configuration_) {
        return false;
    }

    const bool sign_bit = (virtual_address & (1ULL << 47)) != 0;
    const std::uint64_t upper_bits = virtual_address >> 48;

    if (upper_bits != (sign_bit ? 0xFFFFULL : 0ULL)) {
        return false;
    }

    const auto indices = DecodePageAddress(virtual_address);

    const std::uint16_t levels[] = {
        indices.level0,
        indices.level1,
        indices.level2,
        indices.level3
    };

    PageTableId current_id = root_table_;

    bool effective_readable = true;
    bool effective_writable = true;
    bool effective_executable = true;

    for (int level = 0; level < 4; ++level) {
        const PageTable* table = GetTable(current_id);

        if (table == nullptr ||
            static_cast<int>(table->level) != level) {
            return false;
        }

        const auto& entry = table->entries[levels[level]];

        if (!entry.valid) {
            return false;
        }

        effective_readable =
            effective_readable && entry.readable;

        effective_writable =
            effective_writable && entry.writable;

        effective_executable =
            effective_executable && entry.executable;

        if (level < 3) {
            if (!entry.is_table ||
                entry.next_table == InvalidPageTableId) {
                return false;
            }

            current_id = entry.next_table;
            continue;
        }

        if (entry.is_table ||
            (write && !effective_writable) ||
            (execute && !effective_executable) ||
            (!write && !execute && !effective_readable)) {
            return false;
        }

        if (entry.physical_address >
            std::numeric_limits<std::uint64_t>::max() -
            indices.offset) {
            return false;
        }

        physical_address =
            entry.physical_address + indices.offset;

        return true;
    }

    return false;
}

std::size_t PageTableManager::TableCount() const {
    return tables_.size();
}

PageTableId PageTableManager::RootTable() const {
    return root_table_;
}

PageTableIndices DecodePageAddress(
    std::uint64_t virtual_address
) {
    PageTableIndices indices{};

    indices.level0 =
        static_cast<std::uint16_t>((virtual_address >> 39) & 0x1FF);

    indices.level1 =
        static_cast<std::uint16_t>((virtual_address >> 30) & 0x1FF);

    indices.level2 =
        static_cast<std::uint16_t>((virtual_address >> 21) & 0x1FF);

    indices.level3 =
        static_cast<std::uint16_t>((virtual_address >> 12) & 0x1FF);

    indices.offset =
        static_cast<std::uint16_t>(virtual_address & PageOffsetMask);

    return indices;
}

}
