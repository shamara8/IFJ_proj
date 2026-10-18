How to use cmake:
    cmake -B build (if you already have a Makefile and dont want cmake to overwrite it else just use [cmake .] - '.' means in the current directory)
    cmake --build build
    cd build && ctest --output-on-failure / or you can just [./build/run_tests]