#include <iostream>
#include <cstdint>

#include "memory/page_table.h"

int main() {
    using namespace Nexora::Memory;

    PageTableManager manager;

    const auto root = manager.RootTable();

    const auto l1 = manager.CreateTable(PageTableLevel::Level1);
    const auto l2 = manager.CreateTable(PageTableLevel::Level2);
    const auto l3 = manager.CreateTable(PageTableLevel::Level3);

    const auto u1 = manager.CreateTable(PageTableLevel::Level1);
    const auto u2 = manager.CreateTable(PageTableLevel::Level2);
    const auto u3 = manager.CreateTable(PageTableLevel::Level3);

    if (!manager.LinkTable(root, 0, l1)) return 1;
    if (!manager.LinkTable(l1, 0x048, l2, true, false, true)) return 2;
    if (!manager.LinkTable(l2, 0x1A2, l3, true, true, false)) return 3;

    if (!manager.LinkTable(root, 511, u1)) return 4;
    if (!manager.LinkTable(u1, 511, u2)) return 5;
    if (!manager.LinkTable(u2, 511, u3)) return 6;

    if (!manager.MapPage(l3, 0x167, 0x80000000,
        true, true, true)) return 7;

    if (!manager.MapPage(u3, 511, 0x90000000,
        true, true, true)) return 8;

    std::uint64_t physical = 0;

    const std::uint64_t lower_address =
        0x000000123456789AULL;

    const std::uint64_t upper_address =
        0xFFFFFFFFFFFFFFFFULL;

    if (!manager.Translate(lower_address, physical)) return 9;
    if (physical != 0x8000089AULL) return 10;

    if (manager.Translate(lower_address, physical, true)) return 11;
    if (manager.Translate(lower_address, physical, false, true)) return 12;

    if (!manager.Translate(upper_address, physical)) return 13;
    if (physical != 0x90000FFFULL) return 14;

    if (!manager.Translate(upper_address, physical, true)) return 15;
    if (!manager.Translate(upper_address, physical, false, true)) return 16;

    std::cout << "Traducciones y permisos heredados: OK\n";

    if (manager.GetTable(InvalidPageTableId) != nullptr) return 17;
    if (manager.GetTable(999999) != nullptr) return 18;

    std::cout << "Rechazo de identificadores invalidos: OK\n";

    if (manager.LinkTable(root, 0, l1)) return 19;
    if (manager.LinkTable(root, PageTableEntries, l1)) return 20;
    if (manager.LinkTable(root, 1, InvalidPageTableId)) return 21;
    if (manager.LinkTable(root, 1, l2)) return 22;

    std::cout << "Rechazo de enlaces duplicados e invalidos: OK\n";

    if (manager.MapPage(l2, 0, 0xA0000000,
        true, true, true)) return 23;

    if (manager.MapPage(l3, 10, 0x80000001,
        true, true, true)) return 24;

    if (manager.MapPage(l3, 10, 0x80001000,
        false, false, false)) return 25;

    if (manager.MapPage(l3, 0x167, 0xA0000000,
        true, true, true)) return 26;

    std::cout << "Rechazo de mapeos invalidos: OK\n";

    physical = 0xDEADBEEF;

    if (manager.Translate(
        0x0001000000000000ULL, physical
    )) return 27;

    if (physical != 0xDEADBEEF) return 28;

    if (manager.Translate(
        0xFFFE000000000000ULL, physical
    )) return 29;

    if (physical != 0xDEADBEEF) return 30;

    std::cout << "Rechazo de direcciones no canonicas: OK\n";

    if (!manager.MapPage(
        l3, 0x168, 0x0000FFFFFFFFF000ULL,
        true, true, true
    )) return 31;

    if (!manager.Translate(
        0x0000001234568FFFULL, physical
    )) return 32;

    if (physical != 0x0000FFFFFFFFFFFFULL) return 33;

    if (manager.MapPage(
        l3, 0x169, 0x0001000000000000ULL,
        true, true, true
    )) return 34;

    std::cout << "Limite fisico de 48 bits: OK\n";

    PageTableManager manager40(40);

    const auto r40 = manager40.RootTable();
    const auto a40 = manager40.CreateTable(PageTableLevel::Level1);
    const auto b40 = manager40.CreateTable(PageTableLevel::Level2);
    const auto c40 = manager40.CreateTable(PageTableLevel::Level3);

    if (!manager40.LinkTable(r40, 0, a40)) return 35;
    if (!manager40.LinkTable(a40, 0, b40)) return 36;
    if (!manager40.LinkTable(b40, 0, c40)) return 37;

    if (!manager40.MapPage(
        c40, 0, 0x000000FFFFFFF000ULL,
        true, true, true
    )) return 38;

    if (!manager40.Translate(0xFFF, physical)) return 39;
    if (physical != 0x000000FFFFFFFFFFULL) return 40;

    if (manager40.MapPage(
        c40, 1, 0x0000010000000000ULL,
        true, true, true
    )) return 41;

    std::cout << "Limite fisico configurable de 40 bits: OK\n";

    PageTableManager invalid_manager(24);

    if (invalid_manager.Translate(0, physical)) return 42;

    if (invalid_manager.MapPage(
        invalid_manager.RootTable(), 0, 0,
        true, true, true
    )) return 43;

    std::cout << "Rechazo de configuracion fisica invalida: OK\n";

    std::cout << "NEXORA PAGE TABLE: todas las pruebas superadas\n";

    return 0;
}
