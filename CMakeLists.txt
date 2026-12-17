cmake_minimum_required(VERSION 3.20)
project(oop_lab_5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Проверка памяти с AddressSanitizer" OFF)

add_library(LabLib src/book.cpp src/book_criterion.cpp src/search_tree.cpp src/selection.cpp)
target_include_directories(LabLib PUBLIC include)

if(MSVC)
  target_compile_options(LabLib PUBLIC /W4)
else()
  target_compile_options(LabLib PUBLIC -Wall -Wextra -Wpedantic)
endif()

if(ENABLE_SANITIZERS)
  if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Для этой сборки с санитайзерами нужен GCC или Clang")
  endif()
  target_compile_options(LabLib PUBLIC -fsanitize=address -fno-omit-frame-pointer)
  target_link_options(LabLib PUBLIC -fsanitize=address)
endif()

add_executable(lab_app src/main.cpp)
target_link_libraries(lab_app PRIVATE LabLib)

include(CTest)
if(BUILD_TESTING)
  find_package(GTest QUIET)
  if(NOT GTest_FOUND)
    # Подключение Google Test
    include(FetchContent)
    if(POLICY CMP0135)
      cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(
      googletest
      URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    )
    set(BUILD_GMOCK OFF)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()

  add_executable(test_variant tests/test_variant.cpp)
  target_link_libraries(test_variant PRIVATE LabLib GTest::gtest_main)

  include(GoogleTest)
  gtest_discover_tests(test_variant DISCOVERY_MODE PRE_TEST)
endif()
