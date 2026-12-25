cmake_minimum_required(VERSION 3.22)
project(wae_android LANGUAGES CXX)

# Keep the Android and host builds on the same native source graph.
set(WAE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../..")
add_subdirectory("${WAE_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/wae-core")
