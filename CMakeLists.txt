#cmake_minimum_required(VERSION 3.10)
project(optianon LANGUAGES CXX)

find_package(OpenMP)

add_executable(optianon
  src/main.cpp
  src/optianon.cpp
  src/fuzzy.cpp
  src/anon_algs.cpp
)
target_include_directories(optianon PUBLIC include/)
target_include_directories(optianon PUBLIC src/)
target_link_libraries(optianon PRIVATE OpenMP::OpenMP_CXX)
target_compile_options(optianon PRIVATE -O3 -Wall -pedantic)
#target_compile_options(optianon PRIVATE -g -pg)

add_subdirectory(/home/rachel/Documenten/phd/code/optianon/teexgraph /home/rachel/Documenten/phd/code/optianon/teexgraph/build EXCLUDE_FROM_ALL)


target_link_libraries(optianon PRIVATE teexgraphlib)


