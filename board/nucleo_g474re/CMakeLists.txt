# Load the existing master-board generated sources and dependencies.
add_subdirectory(
    "${CMAKE_SOURCE_DIR}/cmake/stm32cubemx"
    "${CMAKE_CURRENT_BINARY_DIR}/stm32cubemx"
)

# Add the handwritten master-board implementation.
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/board.c"
)