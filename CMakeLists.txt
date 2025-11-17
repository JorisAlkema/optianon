cmake_minimum_required(VERSION 3.16)
project(optianon LANGUAGES CXX)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(OPT_USE_OPENMP "Enable OpenMP (if available)" ON)
option(OPT_AVX2       "Enable AVX2 path for bitset intersections" OFF)

# OpenMP (optional)
if(OPT_USE_OPENMP)
  find_package(OpenMP QUIET)
endif()

add_executable(optianon
  src/main.cpp
  src/optianon.cpp
)
target_include_directories(optianon PUBLIC include/)
target_include_directories(optianon PUBLIC src/)
target_link_libraries(optianon PRIVATE OpenMP::OpenMP_CXX)
target_compile_options(optianon PRIVATE -O3 -Wall -pedantic)
#target_compile_options(optianon PRIVATE -g -pg)

if (OPT_AVX2)
  target_compile_definitions(optianon PRIVATE OPT_AVX2=1)
  if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(optianon PRIVATE -mavx2 -mpopcnt)
  endif()
else()
  if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(optianon PRIVATE -mpopcnt)
  endif()
endif()

add_subdirectory(libs/teexgraph EXCLUDE_FROM_ALL)
target_link_libraries(optianon PRIVATE teexgraphlib)


enable_testing()

# test: optianon on calls.csv should reproduce baseline output
add_test(
  NAME calls_regression
  COMMAND bash -c
    "cd ${CMAKE_BINARY_DIR} && \
     ./optianon ${CMAKE_SOURCE_DIR}/datasets/calls.csv \
        | grep -v '^Time passed:' > calls_test.out && \
     diff -u ${CMAKE_SOURCE_DIR}/tests/calls_baseline.out calls_test.out"
)