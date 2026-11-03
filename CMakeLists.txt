cmake_minimum_required(VERSION 3.16)
project(fast-network-anonymization LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenMP REQUIRED)

add_executable(optianon_run
    src/graph_state.cpp
    src/algorithms/greedy.cpp
    src/algorithms/fast_tracking.cpp
    src/algorithms/lns.cpp
    src/algorithms/multistart.cpp
    src/algorithms/sana.cpp
    src/algorithms/top_down_sweep.cpp
    src/main.cpp
)

target_include_directories(optianon_run
    PRIVATE include
)

target_link_libraries(optianon_run
    PRIVATE OpenMP::OpenMP_CXX
)

target_compile_options(optianon_run PRIVATE
    $<$<CONFIG:Release>:-O3>
    $<$<CONFIG:RelWithDebInfo>:-O3 -g>
    -Wall
    -Wextra
    -Wpedantic
)
