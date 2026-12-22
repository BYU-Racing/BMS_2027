cmake_minimum_required(VERSION 3.22)
project(BmsSitl LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(repo ../.. ABSOLUTE)
set(app "${repo}/app")

add_executable(sitl scenarios.cpp sim.cpp hardware.cpp
    ${app}/control/control.cpp ${app}/control/validation.cpp ${app}/safety/SafetyCircuit.c
    ${app}/can/can_bus.c ${app}/can/can_buses.c
    ${app}/can/can_parser.cpp ${app}/can/generated/byu_racing_can.c
    ${repo}/devices/flash_chip/flash.cpp)
target_include_directories(sitl PRIVATE host ${app}/control ${app}/safety
    ${app}/can ${app}/can/generated ${app}/config ${repo}/devices/flash_chip)
set(SITL_OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/build" CACHE PATH "Trace output directory")
target_compile_definitions(sitl PRIVATE SITL_OUTPUT="${SITL_OUTPUT}")
