# CMakeLists for Bootloader HAL drivers and source files

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    main.cpp
    bootloader.cpp
    boot_flash.c
    bootldr_can_parse.cpp
    bootldr_ctrl.cpp

    ${PROJECT_SOURCE_DIR}/app/can/can_bus.c

    ${PROJECT_SOURCE_DIR}/startup_stm32g474xx.s
    ${PROJECT_SOURCE_DIR}/Core/Src/system_stm32g4xx.c

    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal.c
    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_cortex.c
    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash.c
    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash_ex.c
    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_fdcan.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/Core/Inc
    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Inc
    ${PROJECT_SOURCE_DIR}/Drivers/STM32G4xx_HAL_Driver/Inc/Legacy
    ${PROJECT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32G4xx/Include
    ${PROJECT_SOURCE_DIR}/Drivers/CMSIS/Include
    ${PROJECT_SOURCE_DIR}/app/can
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    USE_HAL_DRIVER
    STM32G474xx
    MBEDTLS_CONFIG_FILE="boot_mbedtls_config.h"
)

set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES
    OUTPUT_NAME bootloader
)

# mbedtls for sha256 sums
set(MBEDTLS_DIR ${PROJECT_SOURCE_DIR}/Middlewares/Third_Party/mbedtls)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${MBEDTLS_DIR}/library/sha256.c
    ${MBEDTLS_DIR}/library/platform_util.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${MBEDTLS_DIR}/include
)
