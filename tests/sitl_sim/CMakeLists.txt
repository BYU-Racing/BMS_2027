cmake_minimum_required(VERSION 3.22)
project(BmsSitl LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(repo "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(app "${repo}/app")

add_library(bms_host STATIC sim.cpp hardware.cpp ${app}/tasks/app_bridge.cpp
    ${app}/control/control.cpp ${app}/control/validation.cpp ${app}/safety/safety_circuit.c
    ${app}/can/can_bus.c ${app}/can/can_buses.c
    ${app}/can/can_parser.cpp ${app}/can/generated/byu_racing_can.c
    ${repo}/devices/flash_chip/flash.cpp)
target_compile_definitions(bms_host PRIVATE FW_BMS)
target_include_directories(bms_host PUBLIC . host ${app}/tasks ${app}/control ${app}/safety
    ${app}/can ${app}/can/generated ${app}/config ${repo}/devices/flash_chip)
target_sources(bms_host PRIVATE ${repo}/devices/ltc6811/ltc6811.c host/rtos.cpp)
target_include_directories(bms_host PUBLIC ${repo}/devices/ltc6811)
add_executable(sitl scenarios.cpp)
target_link_libraries(sitl PRIVATE bms_host)
add_executable(sitl_example example.cpp)
target_link_libraries(sitl_example PRIVATE bms_host)
set(SITL_OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/build" CACHE PATH "Trace output directory")
target_compile_definitions(sitl PRIVATE SITL_OUTPUT="${SITL_OUTPUT}")
