# Host-side unit tests (native toolchain, NOT arm-none-eabi).
# Build & run:
#   cmake -S Tests -B build_tests
#   cmake --build build_tests
#   ctest --test-dir build_tests --output-on-failure
#
# These compile the module-under-test against the header-only stubs in Tests/stubs
# with -DTEST_HOST. test_fault_manager is NOT included yet: fault_manager.c pulls
# in bsp_gpio.h (HAL) and safe_state.c (ARM inline asm), so it needs the fault
# core decoupled from the BSP before it can build on a host.
cmake_minimum_required(VERSION 3.16)
project(pfe_unit_tests C)

enable_testing()
set(CMAKE_C_STANDARD 11)
add_compile_definitions(TEST_HOST)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../DataBus/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../App/Inc      # app_log.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../Config       # app_config.h (pulled by app_log.h)
)

add_executable(test_databus test_databus.c ../DataBus/Src/databus.c)
add_test(NAME databus COMMAND test_databus)

add_executable(test_protocol_crc test_protocol_crc.c ../Protocol/Src/protocol_uart.c)
target_include_directories(test_protocol_crc PRIVATE ../Protocol/Inc)
add_test(NAME protocol_crc COMMAND test_protocol_crc)

add_executable(test_rm_scheduler test_rm_scheduler.c ../Scheduler/Src/rm_scheduler.c)
target_include_directories(test_rm_scheduler PRIVATE ../Scheduler/Inc ../Fault/Inc ../App/Inc ../Config)
target_link_libraries(test_rm_scheduler m)
add_test(NAME rm_scheduler COMMAND test_rm_scheduler)
