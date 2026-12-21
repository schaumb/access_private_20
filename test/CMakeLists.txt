cmake_minimum_required (VERSION 3.12)
project (test)


#include_directories("../include")

# add the executable
add_executable(test0 test.cpp)
add_executable(test1 x.cpp y.cpp)
add_executable(test2 new_tests.cpp)
add_executable(test3 issue_tests.cpp)
add_executable(test4 name_tests.cpp)
add_executable(test5 operator_tests.cpp)

set_property(TARGET test0 PROPERTY CXX_STANDARD 20)
set_property(TARGET test1 PROPERTY CXX_STANDARD 20)
set_property(TARGET test2 PROPERTY CXX_STANDARD 20)
set_property(TARGET test3 PROPERTY CXX_STANDARD 20)
set_property(TARGET test4 PROPERTY CXX_STANDARD 20)
set_property(TARGET test5 PROPERTY CXX_STANDARD 20)

# C++23: static operator(), static operator[], operator[] with more parameters, explicit object parameter
if (NOT CMAKE_VERSION VERSION_LESS 3.20)
  add_executable(test5_cpp23 operator_tests.cpp)
  set_property(TARGET test5_cpp23 PROPERTY CXX_STANDARD 23)
endif ()

# C++26 reflection: gcc has it from version 16, behind a flag, and only in the C++26 mode
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
  add_executable(test6_reflection reflection_tests.cpp)
  if (CMAKE_VERSION VERSION_LESS 3.30)
    # CMake knows the flag of C++26 from 3.30: before that it would fall back to an older standard.
    # The standard of the project (CMAKE_CXX_STANDARD) is taken off this target: before CMake 3.26
    # its flag comes after the one given here, and it would win.
    set_property(TARGET test6_reflection PROPERTY CXX_STANDARD)
    target_compile_options(test6_reflection PRIVATE -std=c++26 -freflection)
  else ()
    set_property(TARGET test6_reflection PROPERTY CXX_STANDARD 26)
    set_property(TARGET test6_reflection PROPERTY CXX_STANDARD_REQUIRED ON)
    target_compile_options(test6_reflection PRIVATE -freflection)
  endif ()
endif ()
