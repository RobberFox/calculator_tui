cmake_minimum_required(VERSION 3.25)
project(myproject LANGUAGES C)

#
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Automatically create build/lib and put compiled libraries there
# set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
# set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

find_package(Curses REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(READLINE REQUIRED IMPORTED_TARGET readline)

add_library(calculator STATIC
    calculator.c
)

# NOTE: Main executable and test executable
add_executable(${PROJECT_NAME}
	main.c
	ui/cli.c
)
target_link_libraries(myproject PRIVATE calculator)

add_executable(unit_tests
    tests/test.c
)
target_link_libraries(unit_tests PRIVATE calculator)

# Testing integration
enable_testing()
add_test(NAME calculator_tests COMMAND unit_tests)

# NOTE: Allows to write #include "file.h" without spelling the path
target_include_directories(${PROJECT_NAME} PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include
)

include_directories(${CURSES_INCLUDE_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE
	${CURSES_LIBRARIES}
	PkgConfig::READLINE
)

target_compile_options(myproject PRIVATE
	$<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:Clang>>:
	-Wall
	-Wextra
	-Wpedantic
	-Werror
	-Wshadow
	-Wstrict-prototypes
	-Wmissing-prototypes
	>
)
