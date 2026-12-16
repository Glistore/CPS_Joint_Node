cmake_minimum_required(VERSION 3.20.0)

# Stage config & overlay into the space-free ASCII build directory so Zephyr's
# zephyr_list/dts.cmake does not split "Área de Trabalho" on whitespace.
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/boards/nucleo_h723zg.overlay"
    "${CMAKE_BINARY_DIR}/cps_staged/nucleo_h723zg.overlay"
    COPYONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/prj.conf"
    "${CMAKE_BINARY_DIR}/cps_staged/prj.conf"
    COPYONLY
)
set(APPLICATION_CONFIG_DIR "${CMAKE_BINARY_DIR}/cps_staged" CACHE PATH "" FORCE)
set(DTC_OVERLAY_FILE "${CMAKE_BINARY_DIR}/cps_staged/nucleo_h723zg.overlay" CACHE STRING "" FORCE)
set(CONF_FILE "${CMAKE_BINARY_DIR}/cps_staged/prj.conf" CACHE STRING "" FORCE)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(cps_joint_node)

target_sources(app PRIVATE
    ../src/main.c
    ../src/state_machine.c
)
