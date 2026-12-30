cmake_minimum_required(VERSION 3.10)
project(cic_wireless_aa C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_library(cic_wireless_core
    src/common/usb_identity.c
    src/rtl8811au/usb_probe.c
    src/bluetooth/combox_rfcomm.c
    src/wpp/wpp_frame.c
    src/wpp/aa_transport_state.c)
target_include_directories(cic_wireless_core PUBLIC src)
add_executable(cic_wireless_tests tests/test_core.c)
target_link_libraries(cic_wireless_tests cic_wireless_core)
enable_testing()
add_test(NAME cic_wireless_tests COMMAND cic_wireless_tests)
