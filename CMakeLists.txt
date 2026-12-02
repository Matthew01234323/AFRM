cmake_minimum_required(VERSION 3.20)
project(AFRM VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(afrm_core STATIC
    src/Aircraft.cpp
    src/FuelSystem.cpp
    src/FuelTank.cpp
    src/FlightPlan.cpp
    src/Route.cpp
    src/Weather.cpp
    src/FuelCalculator.cpp
    src/Fleet.cpp
)
target_include_directories(afrm_core PUBLIC include)
target_compile_options(afrm_core PUBLIC -Wall -Wextra -Wpedantic)

add_executable(afrm src/main.cpp)
target_link_libraries(afrm PRIVATE afrm_core)

foreach(name unit_tests integration_tests test_runner generate_cases make_graphs results_charts)
    add_executable(afrm_${name} tests/${name}.cpp)
    target_link_libraries(afrm_${name} PRIVATE afrm_core $<$<PLATFORM_ID:Windows>:psapi>)
endforeach()
