cmake_minimum_required(VERSION 3.22)

# Builds the core logic for the PC and runs it against fake adapters, with no board needed.
project(host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

enable_testing()

set(FIRMWARE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(host_tests
    test_main.c
    test_app.c
    test_byte_ring.c
    test_can_frame.c
    test_slcan.c
    fake_can.c
    fake_clock.c
    fake_host.c
    fake_led.c
    fake_termination.c
    fake_update.c
    ${FIRMWARE_ROOT}/app/app.c
    ${FIRMWARE_ROOT}/app/byte_ring.c
    ${FIRMWARE_ROOT}/app/can_frame.c
    ${FIRMWARE_ROOT}/app/slcan.c
    ${FIRMWARE_ROOT}/app/status_led.c
)
target_include_directories(host_tests PRIVATE ${FIRMWARE_ROOT}/app ${FIRMWARE_ROOT}/ports)
target_compile_options(host_tests PRIVATE -Wall -Wextra -Wconversion -Werror)

add_test(NAME host_tests COMMAND host_tests)
