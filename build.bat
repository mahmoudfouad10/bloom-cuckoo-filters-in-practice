@echo off
rem run from the Project folder
set FF=fastfilter_cpp/fastfilter_cpp
set FFI=-I%FF%/src -I%FF%/benchmarks
set FLAGS=-std=c++17 -O3 -march=native -Isrc
if not exist bin mkdir bin

g++ --version

for %%f in (test_keys test_bloom test_cuckoo test_fast test_urls) do (
    g++ %FLAGS% tests/%%f.cpp -o bin/%%f.exe || exit /b 1
)
g++ %FLAGS% %FFI% tests/test_libs.cpp -o bin/test_libs.exe || exit /b 1
g++ %FLAGS% bench/benchmark_fast.cpp -o bin/benchmark_fast.exe || exit /b 1
g++ %FLAGS% %FFI% bench/benchmark_libs.cpp -o bin/benchmark_libs.exe || exit /b 1
g++ %FLAGS% %FFI% -I%FF%/src/ribbon bench/benchmark_ribbon.cpp -o bin/benchmark_ribbon.exe || exit /b 1
g++ %FLAGS% bench/tune.cpp -o bin/tune.exe || exit /b 1
echo Build done
