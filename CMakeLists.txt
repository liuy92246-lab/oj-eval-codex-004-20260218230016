cmake_minimum_required(VERSION 3.10)
project(bookstore_code CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(code
    src/main.cpp
)

# Optimize for speed; disable RTTI/exceptions are not necessary here
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(code PRIVATE -O2 -pipe -static-libstdc++)
endif()

