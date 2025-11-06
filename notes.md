build commands:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DOPT_USE_OPENMP=ON -DOPT_AVX2=OFF
cmake --build build -j

we might have some CPU's at the uni which can do 8 word bitsects! we need ZEN4
intel AVX512 is also possible but does not have VPOPCNTDQ, so we extract 64 bit lanes and do popcnt, VPOPCNTDQ is vector popcount.
https://mcyoung.xyz/2023/11/27/simd-base64/


simple results:
calls.csv
baseline 6.8
u64: 6.6
avx2:6.3

arena 10 iter
baseline 16.2
u64 15.5
avx2: 15.4

zouden we niet alleen unique nodes kunnen targetten voor onze deletions / d2 neighborhood

zouden we niet een tie breaker kunnen toevoegen die een node deletions prefered naar de grote class ? (moeilijker weer niet-unique te maken)

het lijkt me dat ik experimenten moet doen om optimale budget gap te berekenen, dmv experimenten op real world data maar ook op syntetische data om te kijken wat de belangrijkste graafeigenschappen zijn

wat is het voordeel van fuzzy?

het lijkt me trouwnes update fuzzy_anon() buiten de loop halen ons van m * n^2 -> (budget/recomput gap) *N^2 haalt

en ook twee keer n^2 achter elkaar vanwgege compute GED en conmpute fuzzy anon
zijn nodes in dezelfde class niet hetzelfde kwa fuzzy, dus target classes ipv nodes voor speedup

je halveert budget 2 keer? of vanwege directed graphs?