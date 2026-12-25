#include <cstdint>      // uint64_t
#include <cstdio>       // printf
#include <memory>       // std::make_unique
#include <verilated.h>  // Verilator 运行库
#include "Vregfile.h"   // 未来由 regfile.sv 生成

// 跑 1 个完整时钟周期（给“写入”用的：上升沿采样）
static void step_cycle(Vregfile* top) {
    top->clk = 0;
    top->eval();
    top->clk = 1;
    top->eval();
}

// 检查“实际值 got”是不是等于“期望值 expected”
static bool check_u64(const char* name, uint64_t got, uint64_t expected) {
    if (got != expected) {
        std::printf("[FAIL] %s: expected 0x%016llx, got 0x%016llx\n",
                    name,
                    (unsigned long long)expected,
                    (unsigned long long)got);
        return false;
    }
    std::printf("[PASS] %s: 0x%016llx\n", name, (unsigned long long)got);
    return true;
}

int main(int argc, char** argv) {
    auto contextp = std::make_unique<VerilatedContext>();
    contextp->commandArgs(argc, argv);
    auto top = std::make_unique<Vregfile>(contextp.get());

    // 场景 1：先复位 1 拍（把所有寄存器清零）
    top->rst_n   = 0;
    top->wen     = 0;
    top->rd_addr = 0;
    top->rd_data = 0;
    step_cycle(top.get());
    top->rst_n = 1;

    // 场景 2：尝试往 x0 写入非零值，读出来必须还是 0！
    top->wen      = 1;
    top->rd_addr  = 0;
    top->rd_data  = 0x123456789ABCDEF0ULL;
    step_cycle(top.get());

    top->rs1_addr = 0;
    top->eval(); // 读是组合逻辑：改完地址调一下 eval() 就能立刻读到！
    if (!check_u64("write_x0_ignored", top->rs1_data, 0)) return 1;

    // 场景 3：往 x1 写 0x1111，再往 x2 写 0x2222，然后同时读出来
    top->rd_addr = 1;
    top->rd_data = 0x1111ULL;
    step_cycle(top.get());

    top->rd_addr = 2;
    top->rd_data = 0x2222ULL;
    step_cycle(top.get());

    top->rs1_addr = 1;
    top->rs2_addr = 2;
    top->eval();
    if (!check_u64("read_x1", top->rs1_data, 0x1111ULL)) return 1;
    if (!check_u64("read_x2", top->rs2_data, 0x2222)) return 1;

    // 场景 4：关掉写开关 wen=0，尝试把 x1 改成 0x9999，应该改不动！
    top->wen     = 0;
    top->rd_addr = 1;
    top->rd_data = 0x9999ULL;
    step_cycle(top.get());

    top->rs1_addr = 1;
    top->eval();
    if (!check_u64("wen_0_hold_x1", top->rs1_data, 0x1111ULL)) return 1;

    top->final();
    std::printf("All regfile tests PASSED!\n");
    return 0;
}