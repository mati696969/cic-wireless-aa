cmake_minimum_required(VERSION 3.10)
project(cic_wireless_aa C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(CIC_ENABLE_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)

add_library(cic_wireless_core
    src/common/usb_identity.c
    src/rtl8811au/usb_probe.c
    src/bluetooth/combox_rfcomm.c
    src/wpp/wpp_frame.c
    src/wpp/wpp_stream.c
    src/wpp/aa_transport_state.c
    src/net/aa_tcp_transport.c
    src/platform/qnx6/aa_qnx_socket.c)
target_include_directories(cic_wireless_core PUBLIC src src/platform/qnx6)

add_executable(cic_sh4_probe src/platform/qnx6/cic_probe.c)

add_executable(cic_wireless_tests tests/test_core.c)
target_link_libraries(cic_wireless_tests cic_wireless_core)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cic_wireless_core PRIVATE -Wall -Wextra -Wpedantic)
    # The test suite currently uses assert() for checks; keep assertions active
    # even in Release builds (otherwise side-effecting test expressions vanish).
    target_compile_options(cic_wireless_tests PRIVATE -Wall -Wextra -Wpedantic -UNDEBUG)
    if(CIC_ENABLE_SANITIZERS)
        target_compile_options(cic_wireless_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_compile_options(cic_wireless_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(cic_wireless_tests PRIVATE -fsanitize=address,undefined)
    endif()
endif()

enable_testing()
add_test(NAME cic_wireless_tests COMMAND cic_wireless_tests)
