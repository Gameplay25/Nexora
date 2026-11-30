cmake_minimum_required(VERSION 3.22.1)

project(NEXORA VERSION 0.0.1 LANGUAGES CXX)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(nexora_core STATIC
    nexora_core/common/nexora.cpp
    nexora_core/cpu/cpu_state.cpp
    nexora_core/cpu/decoder.cpp
    nexora_core/cpu/interpreter.cpp
    nexora_core/cpu/nce_block_builder.cpp
    nexora_core/cpu/nce_executable_memory.cpp
    nexora_core/cpu/nce_native_translator.cpp
    nexora_core/cpu/nce_execution_engine.cpp
    nexora_core/memory/memory.cpp
    nexora_core/memory/memory_map.cpp
    nexora_core/memory/memory_manager.cpp
    nexora_core/memory/memory_allocator.cpp
    nexora_core/memory/virtual_memory.cpp
    nexora_core/memory/page_table.cpp
    nexora_core/loader/format_detector.cpp
    nexora_core/loader/file_reader.cpp
    nexora_core/loader/pfs0_parser.cpp
    nexora_core/loader/nsp_parser.cpp
    nexora_core/loader/xci_parser.cpp
    nexora_core/loader/hfs0_parser.cpp
    nexora_core/loader/nca_parser.cpp
    nexora_core/loader/nca_section_reader.cpp
    nexora_core/loader/nca_fs_header.cpp
    nexora_core/loader/nca_integrity_meta.cpp
    nexora_core/loader/romfs_ivfc_header.cpp
    nexora_core/loader/romfs_header.cpp
    nexora_core/loader/romfs_entry.cpp
    nexora_core/loader/romfs_metadata_reader.cpp
    nexora_core/loader/romfs_tree_reader.cpp
    nexora_core/loader/romfs_file_reader.cpp
    nexora_core/loader/romfs_filesystem.cpp
    nexora_core/loader/aes_ctr_reader.cpp
    nexora_core/loader/nca_ctr_section_reader.cpp
    nexora_core/loader/aes128_ecb.cpp
    nexora_core/loader/nca_key_area_decryptor.cpp
    nexora_core/loader/nca_key_area_derivation.cpp
    nexora_core/loader/romfs_inspector.cpp
    nexora_core/loader/nca_fs_header_inspector.cpp
    nexora_core/loader/partition_fs_inspector.cpp
    nexora_core/loader/nca_header_crypto.cpp
    nexora_core/loader/nca_encrypted_key_area.cpp
    nexora_core/loader/nca_key_area_context.cpp
    nexora_core/loader/nca_key_generation.cpp
    nexora_core/loader/nca_key_area_pipeline.cpp
    nexora_core/loader/nca_header_inspector.cpp
    nexora_core/loader/xci_nca_inspector.cpp
    nexora_core/loader/nsp_nca_inspector.cpp
    nexora_core/loader/game_loader.cpp
    nexora_core/loader/key_manager.cpp
)

target_include_directories(nexora_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/nexora_core
)

target_link_libraries(nexora_core PUBLIC OpenSSL::Crypto)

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

add_executable(nexora_loader_format_test
    tests/loader_format_test.cpp
)
target_link_libraries(nexora_loader_format_test PRIVATE nexora_core)

add_executable(nexora_pfs0_parser_test
    tests/pfs0_parser_test.cpp
)
target_link_libraries(nexora_pfs0_parser_test PRIVATE nexora_core)
add_executable(nexora_nsp_parser_test
    tests/nsp_parser_test.cpp
)
target_link_libraries(nexora_nsp_parser_test PRIVATE nexora_core)

add_executable(nexora_file_reader_test
    tests/file_reader_test.cpp
)
target_link_libraries(nexora_file_reader_test PRIVATE nexora_core)

add_executable(nexora_xci_parser_test
    tests/xci_parser_test.cpp
)

target_link_libraries(nexora_xci_parser_test PRIVATE nexora_core)

add_executable(nexora_hfs0_parser_test
    tests/hfs0_parser_test.cpp
)
target_link_libraries(nexora_hfs0_parser_test PRIVATE nexora_core)

add_executable(nexora_xci_partition_test
    tests/xci_partition_test.cpp
)

target_link_libraries(nexora_xci_partition_test PRIVATE nexora_core)

add_executable(nexora_nca_parser_test
    tests/nca_parser_test.cpp
)
target_link_libraries(nexora_nca_parser_test PRIVATE nexora_core)

add_executable(nexora_xci_real_file_test
    tests/xci_real_file_test.cpp
)
target_link_libraries(nexora_xci_real_file_test PRIVATE nexora_core)

add_executable(nca_header_crypto_test
    tests/nca_header_crypto_test.cpp
)
target_link_libraries(nca_header_crypto_test PRIVATE nexora_core)

add_executable(key_manager_test
    tests/key_manager_test.cpp
)
target_link_libraries(key_manager_test PRIVATE nexora_core)

add_executable(nca_header_inspector_test
    tests/nca_header_inspector_test.cpp
)
target_link_libraries(nca_header_inspector_test PRIVATE nexora_core)

add_executable(nexora_nca_encrypted_key_area_test
    tests/nca_encrypted_key_area_test.cpp
)
target_link_libraries(nexora_nca_encrypted_key_area_test PRIVATE nexora_core)

add_executable(nexora_nca_key_area_context_test
    tests/nca_key_area_context_test.cpp
)
target_link_libraries(nexora_nca_key_area_context_test PRIVATE nexora_core)

add_executable(nexora_nca_key_generation_test
    tests/nca_key_generation_test.cpp
)
target_link_libraries(nexora_nca_key_generation_test PRIVATE nexora_core)

add_executable(nexora_xci_nca_inspector_test
    tests/xci_nca_inspector_test.cpp
)
target_link_libraries(nexora_xci_nca_inspector_test PRIVATE nexora_core)

add_executable(nexora_nsp_nca_inspector_test
    tests/nsp_nca_inspector_test.cpp
)
target_link_libraries(nexora_nsp_nca_inspector_test PRIVATE nexora_core)

add_executable(nexora_game_loader_test
    tests/game_loader_test.cpp
)
target_link_libraries(nexora_game_loader_test PRIVATE nexora_core)

add_executable(nexora_nca_section_reader_test
    tests/nca_section_reader_test.cpp
)
target_link_libraries(nexora_nca_section_reader_test PRIVATE nexora_core)

add_executable(nexora_nca_fs_header_test
    tests/nca_fs_header_test.cpp
)
target_link_libraries(nexora_nca_fs_header_test PRIVATE nexora_core)

add_executable(nexora_nca_fs_header_inspector_test
    tests/nca_fs_header_inspector_test.cpp
)
target_link_libraries(nexora_nca_fs_header_inspector_test PRIVATE nexora_core)

add_executable(nexora_nca_integrity_meta_test
    tests/nca_integrity_meta_test.cpp
)
target_link_libraries(nexora_nca_integrity_meta_test PRIVATE nexora_core)

add_executable(nexora_romfs_ivfc_header_test
    tests/romfs_ivfc_header_test.cpp
)
target_link_libraries(nexora_romfs_ivfc_header_test PRIVATE nexora_core)

add_executable(nexora_romfs_inspector_test
    tests/romfs_inspector_test.cpp
)
target_link_libraries(nexora_romfs_inspector_test PRIVATE nexora_core)

add_executable(nexora_romfs_metadata_reader_test
    tests/romfs_metadata_reader_test.cpp
)
target_link_libraries(nexora_romfs_metadata_reader_test PRIVATE nexora_core)

add_executable(nexora_romfs_tree_reader_test
    tests/romfs_tree_reader_test.cpp
)
target_link_libraries(nexora_romfs_tree_reader_test PRIVATE nexora_core)

add_executable(nexora_romfs_file_reader_test
    tests/romfs_file_reader_test.cpp
)
target_link_libraries(nexora_romfs_file_reader_test PRIVATE nexora_core)

add_executable(nexora_romfs_filesystem_test
    tests/romfs_filesystem_test.cpp
)
target_link_libraries(nexora_romfs_filesystem_test PRIVATE nexora_core)

add_executable(nexora_aes_ctr_reader_test
    tests/aes_ctr_reader_test.cpp
)
target_link_libraries(nexora_aes_ctr_reader_test PRIVATE nexora_core)

add_executable(nexora_nca_key_area_derivation_test
    tests/nca_key_area_derivation_test.cpp
)
target_link_libraries(nexora_nca_key_area_derivation_test PRIVATE nexora_core)

add_executable(nexora_nca_key_area_decryptor_test
    tests/nca_key_area_decryptor_test.cpp
)
target_link_libraries(nexora_nca_key_area_decryptor_test PRIVATE nexora_core)

add_executable(nexora_nca_key_area_pipeline_test
    tests/nca_key_area_pipeline_test.cpp
)
target_link_libraries(nexora_nca_key_area_pipeline_test PRIVATE nexora_core)

add_executable(nexora_aes128_ecb_test
    tests/aes128_ecb_test.cpp
)
target_link_libraries(nexora_aes128_ecb_test PRIVATE nexora_core)

add_executable(nexora_romfs_entry_test
    tests/romfs_entry_test.cpp
)
target_link_libraries(nexora_romfs_entry_test PRIVATE nexora_core)

add_executable(nexora_romfs_header_test
    tests/romfs_header_test.cpp
)
target_link_libraries(nexora_romfs_header_test PRIVATE nexora_core)





add_executable(nexora_nca_section_pfs0_test
    tests/nca_section_pfs0_test.cpp
)
target_link_libraries(nexora_nca_section_pfs0_test PRIVATE nexora_core)

add_executable(nexora_partition_fs_inspector_test
    tests/partition_fs_inspector_test.cpp
)
target_link_libraries(nexora_partition_fs_inspector_test PRIVATE nexora_core)

add_executable(nexora_nce_block_builder_test
    tests/nce_block_builder_test.cpp
)
target_link_libraries(nexora_nce_block_builder_test PRIVATE nexora_core)


add_executable(nexora_nce_executable_memory_test
    tests/nce_executable_memory_test.cpp
)
target_link_libraries(nexora_nce_executable_memory_test PRIVATE nexora_core)


add_executable(nexora_nce_native_translator_test
    tests/nce_native_translator_test.cpp
)
target_link_libraries(nexora_nce_native_translator_test PRIVATE nexora_core)

add_executable(nexora_nce_execution_engine_test
    tests/nce_execution_engine_test.cpp
)
target_link_libraries(nexora_nce_execution_engine_test PRIVATE nexora_core)


add_executable(nexora_nca_ctr_section_reader_test
    tests/nca_ctr_section_reader_test.cpp
)
target_link_libraries(nexora_nca_ctr_section_reader_test PRIVATE nexora_core)


add_executable(nexora_nca_fs_header_ctr_test
    tests/nca_fs_header_ctr_test.cpp
)
target_link_libraries(nexora_nca_fs_header_ctr_test PRIVATE nexora_core)
