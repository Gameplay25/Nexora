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

    if (!manager.LinkTable(
        l1, 0x048, l2, true, false, true
    )) return 2;

    if (!manager.LinkTable(
        l2, 0x1A2, l3, true, true, false
    )) return 3;

    if (!manager.LinkTable(root, 511, u1)) return 4;
    if (!manager.LinkTable(u1, 511, u2)) return 5;
    if (!manager.LinkTable(u2, 511, u3)) return 6;

    if (!manager.MapPage(
        l3, 0x167, 0x80000000,
        true, true, true
    )) return 7;

    if (!manager.MapPage(
        u3, 511, 0x90000000,
        true, true, true
    )) return 8;

    std::uint64_t physical = 0;

    const std::uint64_t lower_address =
        0x000000123456789AULL;

    if (!manager.Translate(lower_address, physical)) return 9;
    if (physical != 0x8000089AULL) return 10;

    if (manager.Translate(lower_address, physical, true)) return 11;
    if (manager.Translate(lower_address, physical, false, true)) return 12;

    if (!manager.Translate(
        0xFFFFFFFFFFFFFFFFULL, physical
    )) return 13;

    if (physical != 0x90000FFFULL) return 14;

    if (!manager.Translate(
        0xFFFFFFFFFFFFFFFFULL, physical, true
    )) return 15;

    if (!manager.Translate(
        0xFFFFFFFFFFFFFFFFULL, physical, false, true
    )) return 16;

    std::cout << "Traduccion de region inferior: OK\n";
    std::cout << "Traduccion de region superior: OK\n";
    std::cout << "Permisos heredados de escritura: OK\n";
    std::cout << "Permisos heredados de ejecucion: OK\n";
    std::cout << "Permisos completos en region superior: OK\n";
    std::cout << "NEXORA PAGE TABLE: todas las pruebas superadas\n";

    return 0;
}
