# Copyright (c) 2014 Jarryd Beck
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.

add_executable(options_test main.cpp options.cpp)
target_link_libraries(options_test cxxopts)
add_test(options options_test)

add_executable(options_test_noregex main.cpp options.cpp)
target_link_libraries(options_test_noregex cxxopts)
target_compile_definitions(options_test_noregex PRIVATE CXXOPTS_NO_REGEX)
add_test(options_no_regex options_test_noregex)

# Parsing must not follow the global locale, so run this one in its own binary
# where the locale is replaced before any option is added.
add_executable(locale_test locale.cpp)
target_link_libraries(locale_test cxxopts)
add_test(locale locale_test)

add_executable(locale_test_noregex locale.cpp)
target_link_libraries(locale_test_noregex cxxopts)
target_compile_definitions(locale_test_noregex PRIVATE CXXOPTS_NO_REGEX)
add_test(locale_no_regex locale_test_noregex)

# The exception-based Catch tests cannot exercise exit-on-error mode. Build
# standalone smoke tests with compiler exception support disabled instead.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    foreach(test_target options_test_noexceptions options_test_noexceptions_noregex)
        add_executable(${test_target} no_exceptions.cpp)
        target_link_libraries(${test_target} cxxopts)
        target_compile_definitions(${test_target} PRIVATE CXXOPTS_NO_EXCEPTIONS)
        target_compile_options(${test_target} PRIVATE -fno-exceptions)
        add_test(NAME ${test_target} COMMAND ${test_target})
        add_test(NAME ${test_target}_errors COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:${test_target}>
            -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_exceptions.cmake)
    endforeach()
    target_compile_definitions(options_test_noexceptions_noregex PRIVATE CXXOPTS_NO_REGEX)
endif()

# Run the parser tests under UBSan so undefined behaviour in integer parsing
# (e.g. std::abs(INT64_MIN)) fails the build instead of going unnoticed.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU" AND NOT WIN32)
    foreach(test_target options_test options_test_noregex)
        target_compile_options(${test_target} PRIVATE -fsanitize=undefined -fno-sanitize-recover=undefined)
        set_target_properties(${test_target} PROPERTIES LINK_FLAGS "-fsanitize=undefined -fno-sanitize-recover=undefined")
    endforeach()
endif()

# test if the targets are findable from the build directory
add_test(find-package-test ${CMAKE_CTEST_COMMAND}
    --build-and-test
    "${CMAKE_CURRENT_SOURCE_DIR}/find-package-test"
    "${CMAKE_CURRENT_BINARY_DIR}/find-package-test"
    --build-generator ${CMAKE_GENERATOR}
    --build-makeprogram ${CMAKE_MAKE_PROGRAM}
    --build-options
    "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
    "-DCMAKE_CXX_STANDARD=${CMAKE_CXX_STANDARD}"
    "-DCMAKE_CXX_EXTENSIONS=${CMAKE_CXX_EXTENSIONS}"
    "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
    "-Dcxxopts_DIR=${PROJECT_BINARY_DIR}"
)

# test if the targets are findable when add_subdirectory is used
add_test(add-subdirectory-test ${CMAKE_CTEST_COMMAND}
    --build-and-test
    "${CMAKE_CURRENT_SOURCE_DIR}/add-subdirectory-test"
    "${CMAKE_CURRENT_BINARY_DIR}/add-subdirectory-test"
    --build-generator ${CMAKE_GENERATOR}
    --build-makeprogram ${CMAKE_MAKE_PROGRAM}
    --build-options
    "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
    "-DCMAKE_CXX_STANDARD=${CMAKE_CXX_STANDARD}"
    "-DCMAKE_CXX_EXTENSIONS=${CMAKE_CXX_EXTENSIONS}"
    "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
)

foreach(includedir default relative absolute)
    add_test(pkg-config-${includedir}-test ${CMAKE_CTEST_COMMAND}
        --build-and-test
        "${CMAKE_CURRENT_SOURCE_DIR}/pkg-config-test"
        "${CMAKE_CURRENT_BINARY_DIR}/pkg-config-${includedir}-test"
        --build-generator ${CMAKE_GENERATOR}
        --build-makeprogram ${CMAKE_MAKE_PROGRAM}
        --build-options
        "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
        "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
        "-DTEST_INCLUDEDIR=${includedir}"
    )
endforeach()

add_executable(link_test link_a.cpp link_b.cpp)
target_link_libraries(link_test cxxopts)
add_test(NAME link_test COMMAND link_test)

if(("${CMAKE_CXX_COMPILER_ID}" MATCHES "Clang") AND ("${CMAKE_SYSTEM}" MATCHES "Linux"))
    add_executable(fuzzer fuzz.cpp)
    target_link_libraries(fuzzer PRIVATE cxxopts)
    target_compile_options(fuzzer PRIVATE -fsanitize=fuzzer)
    target_link_options(fuzzer PRIVATE -fsanitize=fuzzer)
endif()
