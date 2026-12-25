cmake_minimum_required(VERSION 3.27)
project(rv64_linux_cpu LANGUAGES CXX)

find_package(verilator REQUIRED)

# ===== 积木 1：smoke 测试 =====
add_executable(sim_smoke sim/sim_main.cpp)
target_compile_features(sim_smoke PUBLIC cxx_std_20)

verilate(sim_smoke
    SOURCES rtl/smoke.sv
    PREFIX Vsmoke
    TOP_MODULE smoke
    VERILATOR_ARGS -Wall
)

# ===== 积木 2：pc 模块测试 =====
set(PC_SRCS rtl/cpu/pc.sv)

add_executable(test_pc sim/tests/test_pc.cpp)
target_compile_features(test_pc PRIVATE cxx_std_20)

verilate(test_pc
    SOURCES ${PC_SRCS}
    PREFIX Vpc
    TOP_MODULE pc
    TRACE
    VERILATOR_ARGS -Wall
)

# ===== 积木 3：regfile 模块测试 =====
set(REGFILE_SRCS rtl/regfile/regfile.sv)

add_executable(test_regfile sim/tests/test_regfile.cpp)
target_compile_features(test_regfile PRIVATE cxx_std_20)

verilate(test_regfile
    SOURCES ${REGFILE_SRCS}
    PREFIX Vregfile
    TOP_MODULE regfile
    VERILATOR_ARGS -Wall
)

# ===== 积木 4：alu 模块测试 =====
set(ALU_SRCS rtl/alu/alu.sv)

add_executable(test_alu sim/tests/test_alu.cpp)
target_compile_features(test_alu PRIVATE cxx_std_20)

verilate(test_alu
    SOURCES ${ALU_SRCS}
    PREFIX Valu
    TOP_MODULE alu
    VERILATOR_ARGS -Wall
)
# ===== 积木 5：imm_gen 模块测试 =====

set(IMM_SRCS rtl/decoder/imm_gen.sv)

add_executable(test_imm sim/tests/test_imm.cpp)
target_compile_features(test_imm PRIVATE cxx_std_20)

verilate(test_imm
    SOURCES ${IMM_SRCS}
    PREFIX Vimm_gen
    TOP_MODULE imm_gen
    VERILATOR_ARGS -Wall
)

# ===== 积木 6：RV64I 单周期 CPU v1 测试 =====
set(CPU_SRCS
    rtl/cpu/cpu_top.sv
    rtl/cpu/pc.sv
    rtl/decoder/decoder.sv
    rtl/decoder/imm_gen.sv
    rtl/regfile/regfile.sv
    rtl/alu/alu.sv
)

add_executable(test_cpu_v1 sim/tests/test_cpu_v1.cpp)
target_compile_features(test_cpu_v1 PRIVATE cxx_std_20)

verilate(test_cpu_v1
    SOURCES ${CPU_SRCS}
    PREFIX Vcpu_top
    TOP_MODULE cpu_top
    VERILATOR_ARGS -Wall
)

# ===== 自动化测试（CTest） =====
enable_testing()
add_test(NAME pc      COMMAND test_pc)
add_test(NAME regfile COMMAND test_regfile)
add_test(NAME alu     COMMAND test_alu)
add_test(NAME imm_gen COMMAND test_imm)
add_test(NAME cpu_v1  COMMAND test_cpu_v1)