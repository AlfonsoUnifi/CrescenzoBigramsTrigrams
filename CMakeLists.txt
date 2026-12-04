cmake_minimum_required(VERSION 4.3)
project(CrescenzoBigramsTrigrams)

set(CMAKE_CXX_STANDARD 20)
set(OpenMP_ROOT "/opt/homebrew/opt/libomp")
find_package(OpenMP REQUIRED)

add_executable(CrescenzoBigramsTrigrams_seq main.cpp)

add_executable(CrescenzoBigramsTrigrams_par main_par.cpp)
target_link_libraries(CrescenzoBigramsTrigrams_par PRIVATE OpenMP::OpenMP_CXX)