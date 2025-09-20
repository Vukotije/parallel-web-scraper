cmake_minimum_required(VERSION 3.20)
project(ParallelWebScraper VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable compile_commands.json (useful for VSCode/Clangd)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Prefer shared libs (portable, avoids static CRT issues on Windows)
set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "")

# Find packages via vcpkg toolchain
find_package(cpr CONFIG REQUIRED)
find_package(lexbor CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(TBB CONFIG REQUIRED)

# Gather sources
file(GLOB_RECURSE SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/ParallelWebScraper/src/*.cpp"
)
file(GLOB_RECURSE HEADERS
    "${CMAKE_CURRENT_SOURCE_DIR}/ParallelWebScraper/include/*.h"
)

add_executable(ParallelWebScraper ${SOURCES} ${HEADERS})

target_include_directories(ParallelWebScraper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/ParallelWebScraper/include
)

target_link_libraries(ParallelWebScraper PRIVATE
    cpr::cpr
    lexbor::lexbor
    nlohmann_json::nlohmann_json
    TBB::tbb
)

# Copy runtime files (config + data)
add_custom_command(TARGET ParallelWebScraper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/config.json"
        "$<TARGET_FILE_DIR:ParallelWebScraper>/config.json"
)

add_custom_command(TARGET ParallelWebScraper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:ParallelWebScraper>/data"
)
