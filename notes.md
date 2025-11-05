build commands:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DOPT_USE_OPENMP=ON -DOPT_AVX2=OFF
cmake --build build -j