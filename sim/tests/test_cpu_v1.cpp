#include <cstdint>      // uint32_t, uint64_t
#include <cstdio>       // printf
#include <memory>       // std::make_unique
#include <verilated.h>  // Verilator 运行库
#include "Vcpu_top.h"   // 未来由 cpu_top.sv 生成

int main(int argc, char** argv) {
    auto contextp = std::make_unique<VerilatedContext>();
    contextp->commandArgs(argc, argv);
    auto top = std::make_unique<Vcpu_top>(contextp.get());

    // 6 条真实 RV64I 机器码（放在内存起始地址 0x80000000 开始的位置）
    const uint32_t prog[] = {
        0x00a00093U, // addi x1, x0, 10
        0x01400113U, // addi x2, x0, 20
        0x002081b3U, // add  x3, x1, x2
        0x40110233U, // sub  x4, x2, x1
        0x800002b7U, // lui  x5, 0x80000
        0x00219313U, // slli x6, x3, 2
    };
    const char* asm_str[] = {
        "addi x1, x0, 10",
        "addi x2, x0, 20",
        "add  x3, x1, x2",
        "sub  x4, x2, x1",
        "lui  x5, 0x80000",
        "slli x6, x3, 2",
    };
    const uint8_t  exp_rd[]  = { 1, 2, 3, 4, 5, 6 };
    const uint64_t exp_val[] = {
        10ULL,
        20ULL,
        30ULL/* TODO 1: x1 + x2 = 10 + 20 = 多少？（加 ULL 后缀） */,
        10ULL,
        0xffffffff80000000ULL,
        120ULL/* TODO 2: x3 左移 2 位（30 * 4）= 多少？（加 ULL 后缀） */,
    };

    // 1. 复位 1 拍（NOP = 0x00000013 = addi x0, x0, 0）
    top->rst_n = 0;
    top->inst  = 0x00000013U;
    top->clk   = 0; top->eval();
    top->clk   = 1; top->eval();
    top->rst_n = 1;

    // 2. 逐条执行 6 条指令（每 1 拍执行完 1 条）
    for (int i = 0; i < 6; i++) {
        // 按当前 PC 从 prog[] 里取出对应的 32 位指令
        uint64_t pc  = top->pc_out;
        int      idx = (int)((pc - 0x80000000ULL) / 4ULL);
        top->inst    = prog[idx];

        // 低电平阶段：组合逻辑已经算完，抓下准备写回的结果来核对
        top->clk = 0;
        top->eval();
        uint8_t  wen = top->dbg_wb_wen;
        uint8_t  rd  = top->dbg_wb_rd;
        uint64_t val = top->dbg_wb_data;

        if (!wen || rd != exp_rd[i] || val != exp_val[i]) {
            std::printf("[FAIL] PC=0x%016llx (%s): got x%u=0x%016llx, expected x%u=0x%016llx\n",
                        (unsigned long long)pc, asm_str[i],
                        rd, (unsigned long long)val,
                        exp_rd[i], (unsigned long long)exp_val[i]);
            return 1;
        }
        std::printf("[PASS] PC=0x%016llx  x%u = 0x%016llx  (%s)\n",
                    (unsigned long long)pc, rd, (unsigned long long)val, asm_str[i]);

        // 上升沿：寄存器堆真正写入 rd，同时 PC + 4！
        top->clk = 1;
        top->eval();
    }

    top->final();
    std::printf("First RV64I program PASSED!\n");
    return 0;
}