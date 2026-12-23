cmake_minimum_required(VERSION 3.16)
project(rv64_linux_cpu LANGUAGES CXX)

find_package(verilator REQUIRED)

add_executable(sim_smoke sim/sim_main.cpp)
target_compile_features(sim_smoke PUBLIC cxx_std_20)

verilate(sim_smoke
    SOURCES rtl/smoke.sv
    PREFIX Vsmoke
    TOP_MODULE smoke
    VERILATOR_ARGS -Wall
)