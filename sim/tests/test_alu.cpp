#include <cstdint>      // uint64_t
#include <cstdio>       // printf
#include <memory>       // std::make_unique
#include <verilated.h>  // Verilator 运行库
#include "Valu.h"       // 未来由 alu.sv 生成

// 跑一次 ALU 运算并检查结果（组合逻辑，不用时钟！）
static bool test_op(Valu* top, const char* name, uint8_t op, uint64_t a, uint64_t b, uint64_t expected) {
    top->alu_op = op;
    top->a      = a;
    top->b      = b;
    top->eval(); // 改完输入调 eval()，立刻得到新结果

    if (top->result != expected) {
        std::printf("[FAIL] %s: expected 0x%016llx, got 0x%016llx\n",
                    name,
                    (unsigned long long)expected,
                    (unsigned long long)top->result);
        return false;
    }
    std::printf("[PASS] %s: 0x%016llx\n", name, (unsigned long long)top->result);
    return true;
}

int main(int argc, char** argv) {
    auto contextp = std::make_unique<VerilatedContext>();
    contextp->commandArgs(argc, argv);
    auto top = std::make_unique<Valu>(contextp.get());

    // 对应 alu.sv 里的编号：0=ADD 1=SUB 2=SLL 3=SLT 4=SLTU 5=XOR 6=SRL 7=SRA 8=OR 9=AND
    if (!test_op(top.get(), "ADD",  0, 10ULL, 3ULL, 13ULL)) return 1;
    if (!test_op(top.get(), "SUB",  1, 10ULL, 3ULL, 7ULL))  return 1;
    if (!test_op(top.get(), "SLL",  2, 10ULL, 3ULL, 80ULL)) return 1;
    if (!test_op(top.get(), "XOR",  5, 10ULL, 3ULL, 9ULL))  return 1;
    if (!test_op(top.get(), "OR",   8, 10ULL, 3ULL, 11ULL)) return 1;
    if (!test_op(top.get(), "AND",  9, 10ULL, 3ULL, 2ULL))  return 1;

    // 重点对比 1：0xFFFFFFFFFFFFFFFF 既是“有符号的 -1”，也是“无符号的最大数”
    const uint64_t all_ones = 0xFFFFFFFFFFFFFFFFULL;
    if (!test_op(top.get(), "SLT",  3, all_ones, 1ULL, 1ULL)) return 1;
    if (!test_op(top.get(), "SLTU", 4, all_ones, 1ULL, 0ULL)) return 1;

    // 重点对比 2：0xFFFFFFFFFFFFFFF8 是有符号的 -8
    const uint64_t neg8 = 0xFFFFFFFFFFFFFFF8ULL;
    if (!test_op(top.get(), "SRL",  6, neg8, 2ULL, 0x3FFFFFFFFFFFFFFEULL)) return 1; // 逻辑右移，左边补 0
    if (!test_op(top.get(), "SRA",  7, neg8, 2ULL, 0xFFFFFFFFFFFFFFFEULL)) return 1;

    top->final();
    std::printf("All ALU tests PASSED!\n");
    return 0;
}