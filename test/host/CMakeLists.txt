# Test sul PC delle regole del Bit (components/bit_core/bit_core.c, C puro).
#   cmake -S test/host -B build-host && cmake --build build-host && ctest --test-dir build-host --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(bit_core_test C)

set(core "${CMAKE_CURRENT_LIST_DIR}/../../components/bit_core")
add_executable(test_bit_core test_bit_core.c "${core}/bit_core.c")
target_include_directories(test_bit_core PRIVATE "${core}/include")
target_compile_options(test_bit_core PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_bit_core PRIVATE m)

enable_testing()
add_test(NAME bit_core COMMAND test_bit_core)
