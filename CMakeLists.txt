cmake_minimum_required(VERSION 3.22)
project(wae_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(wae_core STATIC
    engine/src/engine_runtime.cpp
)
target_include_directories(wae_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine/include
)
set_target_properties(wae_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(wae_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
    )
endif()

if(ANDROID)
    add_library(wae_jni SHARED
        platform/android/jni/engine_jni.cpp
    )
    target_link_libraries(wae_jni PRIVATE wae_core)
    target_compile_options(wae_jni PRIVATE
        -Wall -Wextra -Wpedantic -fvisibility=hidden
    )
else()
    include(CTest)
    if(BUILD_TESTING)
        find_package(Threads REQUIRED)
        add_executable(wae_core_tests
            tests/native/engine_runtime_test.cpp
        )
        target_link_libraries(wae_core_tests PRIVATE wae_core Threads::Threads)
        add_test(NAME wae_core_tests COMMAND wae_core_tests)
    endif()
endif()
