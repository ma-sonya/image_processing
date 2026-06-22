cmake_minimum_required(VERSION 2.8.12)
project(sklm_test)

add_compile_options(-std=c++14)

include_directories(test_cpp)
set(SOURCES 
        test_cpp/Avx2Helpers.cpp
        test_cpp/Image.cpp
        test_cpp/ImageProcessing.cpp
        test_cpp/ImageProcessingHelpers.cpp
        test_cpp/main.cpp
        test_cpp/Test.cpp
        test_cpp/Timer.cpp
)

set(HEADERS
    test_cpp/Avx2Helpers.hpp
    test_cpp/Image.h
    test_cpp/ImageProcessing.h
    test_cpp/ImageProcessingHelpers.hpp
    test_cpp/MultithreadHelpers.hpp
    test_cpp/jpeg_decoder.h
    test_cpp/SimpleBarrier.hpp
    test_cpp/Test.h
    test_cpp/Timer.h
)

add_executable(sklm_test ${SOURCES} ${HEADERS})

target_compile_options(sklm_test PRIVATE -mavx2)

option(ENABLE_ASAN  "AddressSanitizer + LeakSanitizer" OFF)
option(ENABLE_TSAN  "ThreadSanitizer"                  OFF)
option(ENABLE_UBSAN "UndefinedBehaviorSanitizer"        OFF)

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address,leak -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,leak)
endif()

if(ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
endif()

if(ENABLE_UBSAN)
    add_compile_options(-fsanitize=undefined)
    add_link_options(-fsanitize=undefined)
endif()