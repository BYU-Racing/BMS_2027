cmake_minimum_required(VERSION 3.22)
project(BmsSitl LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(repo ../.. ABSOLUTE)
set(app "${repo}/app")

add_executable(sitl scenarios.cpp sim.cpp hardware.cpp
    ${app}/control/control.cpp ${app}/safety/SafetyCircuit.c
    ${app}/can/can_bus.c ${app}/can/can_buses.c
    ${repo}/devices/flash_chip/flash.cpp)
target_include_directories(sitl PRIVATE host ${app}/control ${app}/safety
    ${app}/can ${app}/config ${repo}/devices/flash_chip)
target_compile_definitions(sitl PRIVATE SITL_OUTPUT="${CMAKE_CURRENT_SOURCE_DIR}/build")

# Optional BYU CAN_DBC checkout (x64 MSVC Release). Raw CAN works independently.
set(CAN_DBC_DIR "${repo}/../CAN_DBC" CACHE PATH "CAN_DBC checkout")
set(dbc "${CAN_DBC_DIR}/build/dbcppp/Release")
if(MSVC AND EXISTS "${dbc}/dbcppp.lib" AND EXISTS "${dbc}/dbcppp.dll"
        AND EXISTS "${CAN_DBC_DIR}/dbcppp/include/dbcppp/Network.h"
        AND EXISTS "${app}/can/parsing/can_parser.hpp"
        AND EXISTS "${app}/can/parsing/can_parser.cpp"
        AND EXISTS "${app}/can/parsing/signal_map.cpp")
    target_sources(sitl PRIVATE ${app}/can/parsing/can_parser.cpp ${app}/can/parsing/signal_map.cpp)
    target_include_directories(sitl PRIVATE ${CAN_DBC_DIR}/dbcppp/include ${app}/can/parsing)
    target_link_libraries(sitl PRIVATE "${dbc}/dbcppp.lib")
    target_compile_definitions(sitl PRIVATE "$<$<CONFIG:Release>:SITL_DBC=\"${repo}/candbc/BYU_Racing_CAN.dbc\">")
    add_custom_command(TARGET sitl POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${dbc}/dbcppp.dll" "$<TARGET_FILE_DIR:sitl>")
endif()
