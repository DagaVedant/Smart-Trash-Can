cmake_minimum_required(VERSION 3.16)
project(sortlogic_test CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(sortlogic_test test_sortlogic.cpp ../components/sortlogic/sortlogic.cpp)
target_include_directories(sortlogic_test PRIVATE ../components/sortlogic/include)
target_compile_definitions(sortlogic_test PRIVATE
    JURISDICTION_YAML="${CMAKE_CURRENT_SOURCE_DIR}/jurisdiction.yaml")
if(NOT MSVC)
    target_compile_options(sortlogic_test PRIVATE -Wall -Wextra -Werror)
endif()

enable_testing()
add_test(NAME sortlogic COMMAND sortlogic_test)
