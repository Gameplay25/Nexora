cmake_minimum_required(VERSION 3.22.1)

project(NEXORA VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(nexora_core STATIC
    nexora_core/common/nexora.cpp
    nexora_core/cpu/cpu_state.cpp
    nexora_core/cpu/decoder.cpp
    nexora_core/cpu/interpreter.cpp
    nexora_core/memory/memory.cpp
    nexora_core/memory/memory_map.cpp
    nexora_core/memory/memory_manager.cpp
    nexora_core/memory/memory_allocator.cpp
    nexora_core/memory/virtual_memory.cpp
    nexora_core/memory/page_table.cpp
)

target_include_directories(nexora_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/nexora_core
)

target_compile_options(nexora_core PRIVATE
    -O2
    -Wall
    -Wextra
)

add_executable(nexora_virtual_memory_test
    tests/virtual_memory_test.cpp
)
target_link_libraries(nexora_virtual_memory_test PRIVATE nexora_core)

add_executable(nexora_allocator_test
    tests/allocator_test.cpp
)
target_link_libraries(nexora_allocator_test PRIVATE nexora_core)

add_executable(nexora_page_table_test
    tests/page_table_test.cpp
)
target_link_libraries(nexora_page_table_test PRIVATE nexora_core)

add_executable(nexora_cpu_state_test
    tests/cpu_state_test.cpp
)
target_link_libraries(nexora_cpu_state_test PRIVATE nexora_core)

add_executable(nexora_decoder_test
    tests/decoder_test.cpp
)
target_link_libraries(nexora_decoder_test PRIVATE nexora_core)

add_executable(nexora_interpreter_test
    tests/interpreter_test.cpp
)
target_link_libraries(nexora_interpreter_test PRIVATE nexora_core)

add_executable(nexora_interpreter_flags_test
    tests/interpreter_flags_test.cpp
)
target_link_libraries(nexora_interpreter_flags_test PRIVATE nexora_core)

add_executable(nexora_logical_test
    tests/logical_test.cpp
)
target_link_libraries(nexora_logical_test PRIVATE nexora_core)

add_executable(nexora_compare_test
    tests/compare_test.cpp
)
target_link_libraries(nexora_compare_test PRIVATE nexora_core)

add_executable(nexora_branch_test
    tests/branch_test.cpp
)
target_link_libraries(nexora_branch_test PRIVATE nexora_core)

add_executable(nexora_branch_immediate_test
    tests/branch_immediate_test.cpp
)
target_link_libraries(nexora_branch_immediate_test PRIVATE nexora_core)

add_executable(nexora_branch_compare_zero_test
    tests/branch_compare_zero_test.cpp
)
target_link_libraries(nexora_branch_compare_zero_test PRIVATE nexora_core)

add_executable(nexora_branch_test_bit_test
    tests/branch_test_bit_test.cpp
)
target_link_libraries(nexora_branch_test_bit_test PRIVATE nexora_core)

add_executable(nexora_branch_register_test
    tests/branch_register_test.cpp
)
target_link_libraries(nexora_branch_register_test PRIVATE nexora_core)

add_executable(nexora_address_generation_test
    tests/address_generation_test.cpp
)
target_link_libraries(nexora_address_generation_test PRIVATE nexora_core)

add_executable(nexora_move_wide_test
    tests/move_wide_test.cpp
)
target_link_libraries(nexora_move_wide_test PRIVATE nexora_core)

add_executable(nexora_load_store_test
    tests/load_store_test.cpp
)
target_link_libraries(nexora_load_store_test PRIVATE nexora_core)
