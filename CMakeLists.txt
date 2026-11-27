cmake_minimum_required(VERSION 4.3)
project(CrescenzoBigramsTrigrams)

set(CMAKE_CXX_STANDARD 20)
set(OpenMP_ROOT "/opt/homebrew/opt/libomp")
find_package(OpenMP REQUIRED)

add_executable(CrescenzoBigramsTrigrams main.cpp)

target_link_libraries(CrescenzoBigramsTrigrams PRIVATE OpenMP::OpenMP_CXX)

