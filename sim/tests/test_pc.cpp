#include <cstdint>           // 提供 uint64_t（64位无符号整数）
#include <cstdio>            // 提供 printf
#include <memory>            // 提供 std::make_unique
#include <verilated.h>       // Verilator 运行库
#include <verilated_vcd_c.h> // VCD 波形记录库
#include "Vpc.h"             // 由 pc.sv 自动生成的头文件

// 跑 1 个完整时钟周期：clk=0 维持5单位，再 clk=1（上升沿采样）维持5单位
static void step_cycle(VerilatedContext* ctx, Vpc* top, VerilatedVcdC* tfp) {
    top->clk = 0;
    top->eval();            // 让电路按当前输入重新算一遍
    tfp->dump(ctx->time()); // 把这一刻所有信号的值“拍一张快照”写进 pc.vcd
    ctx->timeInc(5);        // 仿真时间往后拨 5 个单位

    top->clk = 1;
    top->eval();
    tfp->dump(ctx->time());
    ctx->timeInc(5);
}

// 检查当前 pc_out 是否等于期望值 expected；不对就打印报错并返回 false
static bool check_pc(const char* name, Vpc* top, uint64_t expected) {
    if (top->pc_out != expected) {
        std::printf("[FAIL] %s: expected 0x%016llx, got 0x%016llx\n",
                    name,
                    (unsigned long long)expected,
                    (unsigned long long)top->pc_out);
        return false;
    }
    std::printf("[PASS] %s: pc = 0x%016llx\n",
                name,
                (unsigned long long)top->pc_out);
    return true;
}

int main(int argc, char** argv) {
    // 1. 创建仿真总管，并打开波形追踪开关
    auto contextp = std::make_unique<VerilatedContext>();
    contextp->commandArgs(argc, argv);
    contextp->traceEverOn(true);

    // 2. 创建你的 pc 硬件模块
    auto top = std::make_unique<Vpc>(contextp.get());

    // 3. 创建波形文件 pc.vcd，并把 top 的信号挂上去
    auto tfp = std::make_unique<VerilatedVcdC>();
    top->trace(tfp.get(), 99);
    tfp->open("pc.vcd");

    // 4. 开始逐个场景测试
    // 场景 1：复位测试（同步低电平复位 rst_n）
    top->rst_n     = 0;
    top->pc_en     = 0;
    top->jump_en   = 0;
    top->jump_addr = 0;
    step_cycle(contextp.get(), top.get(), tfp.get());
    if (!check_pc("reset", top.get(), 0x80000000ULL)) return 1;

    // 场景 2：释放复位，打开 pc_en，顺序执行 2 拍
    top->rst_n = 1;
    top->pc_en = 1;
    step_cycle(contextp.get(), top.get(), tfp.get());
    if (!check_pc("seq_1", top.get(), 0x80000004ULL)) return 1;

    step_cycle(contextp.get(), top.get(), tfp.get());
    if (!check_pc("seq_2", top.get(), 0x80000008ULL)) return 1;

    // 场景 3：跳转测试
    top->jump_en   = 1;
    top->jump_addr = 0x80001000ULL;
    step_cycle(contextp.get(), top.get(), tfp.get());
    if (!check_pc("jump", top.get(), 0x80001000ULL)) return 1;

    // 场景 4：暂停保持（stall）测试
    top->pc_en   = 0;
    top->jump_en = 0;
    step_cycle(contextp.get(), top.get(), tfp.get());
    if (!check_pc("stall", top.get(), 0x80001000ULL)) return 1;

    // 5. 收尾：先把波形写盘，再结束仿真
    tfp->close();
    top->final();
    std::printf("All PC tests PASSED!\n");
    return 0;
}