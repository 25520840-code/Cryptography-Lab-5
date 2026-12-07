cmake_minimum_required(VERSION 3.16)
project(nt2205_lab05 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
find_package(OpenSSL 3.0 REQUIRED)

add_library(nt_hash SHARED src/nt_hash.cpp)
target_include_directories(nt_hash PUBLIC src)
target_link_libraries(nt_hash PRIVATE OpenSSL::Crypto)
set_target_properties(nt_hash PROPERTIES CXX_VISIBILITY_PRESET hidden)

add_executable(hashtool src/hashcli.cpp)
target_link_libraries(hashtool PRIVATE nt_hash)
set_target_properties(nt_hash hashtool PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
