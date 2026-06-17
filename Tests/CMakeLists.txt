# Host-side unit tests (native toolchain, NOT arm-none-eabi).
# Build & run:
#   cmake -S Tests -B build_tests
#   cmake --build build_tests
#   ctest --test-dir build_tests --output-on-failure
#
# These compile the module-under-test against the header-only stubs in Tests/stubs
# with -DTEST_HOST. Add more suites below as their host stubs/recipes are made
# self-contained (test_fault_manager / test_rm_scheduler currently pull in
# safe_state.c which contains ARM-only inline asm, and test_protocol_crc pulls in
# the UART hardware path — those need host stubs before they can be added here).
cmake_minimum_required(VERSION 3.16)
project(pfe_unit_tests C)

enable_testing()
set(CMAKE_C_STANDARD 11)
add_compile_definitions(TEST_HOST)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../DataBus/Inc
)

add_executable(test_databus test_databus.c ../DataBus/Src/databus.c)
add_test(NAME databus COMMAND test_databus)
