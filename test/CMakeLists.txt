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

# the operators of C++23: static operator(), static operator[], operator[] with more parameters
if (NOT CMAKE_VERSION VERSION_LESS 3.20)
  add_executable(test5_cpp23 operator_tests.cpp)
  set_property(TARGET test5_cpp23 PROPERTY CXX_STANDARD 23)
endif ()
