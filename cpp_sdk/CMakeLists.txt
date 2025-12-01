cmake_minimum_required(VERSION 3.10)
project(nado_sdk_cpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenSSL
find_package(OpenSSL REQUIRED)

# Include directories
include_directories(include)
include_directories(${OPENSSL_INCLUDE_DIR})

# Source files
file(GLOB SOURCES "src/*.cpp")

# Remove main.cpp from library sources if we build a library, but here we build a test executable.
# Let's split into library and test executable.
list(REMOVE_ITEM SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

# Library
add_library(nado_sdk ${SOURCES})
target_link_libraries(nado_sdk ${OPENSSL_LIBRARIES})

# Test Executable
add_executable(nado_sdk_test src/main.cpp)
target_link_libraries(nado_sdk_test nado_sdk ${OPENSSL_LIBRARIES})

# Compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(nado_sdk PRIVATE -Wall -Wextra -Wno-deprecated-declarations)
    target_compile_options(nado_sdk_test PRIVATE -Wall -Wextra -Wno-deprecated-declarations)
endif()
