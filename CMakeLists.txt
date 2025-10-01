cmake_minimum_required(VERSION 3.15)
project(BinaryCount VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(binary_count
	src/main.cpp
)

# Enable higher warning levels where supported
if (MSVC)
	target_compile_options(binary_count PRIVATE /W4 /permissive-)
else()
	target_compile_options(binary_count PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Allow large file support flags on POSIX (not needed on Windows)
if (UNIX)
	target_compile_definitions(binary_count PRIVATE _FILE_OFFSET_BITS=64)
endif()

install(TARGETS binary_count RUNTIME DESTINATION bin)
