#include <cstdint>      // uint32_t, uint64_t
#include <cstdio>       // printf
#include <memory>       // std::make_unique
#include <verilated.h>  // Verilator 运行库
#include "Vimm_gen.h"   // 未来由 imm_gen.sv 生成

static bool test_imm(Vimm_gen* top, const char* name,
                     uint8_t sel, uint32_t inst, uint64_t expected) {
    top->imm_sel = sel;
    top->inst    = inst;
    top->eval();

    if (top->imm_out != expected) {
        std::printf("[FAIL] %s: expected 0x%016llx, got 0x%016llx\n",
                    name,
                    (unsigned long long)expected,
                    (unsigned long long)top->imm_out);
        return false;
    }
    std::printf("[PASS] %s: 0x%016llx\n", name, (unsigned long long)top->imm_out);
    return true;
}

int main(int argc, char** argv) {
    auto contextp = std::make_unique<VerilatedContext>();
    contextp->commandArgs(argc, argv);
    auto top = std::make_unique<Vimm_gen>(contextp.get());

    // 对应 imm_gen.sv：0=I  1=S  2=B  3=U  4=J
    // 1. I 型：addi x1, x0, -1  （符号扩展后的 64 位 -1）
    if (!test_imm(top.get(), "I_neg1",  0, 0xfff00093U, 0xffffffffffffffffULL)) return 1;

    // 2. S 型：sd x2, -16(x1)   （-16 = 0xfffffffffffffff0）
    if (!test_imm(top.get(), "S_neg16", 1, 0xfe20b823U, 0xfffffffffffffff0ULL)) return 1;

    // 3. B 型：beq x0, x0, -8   （-8 = 0xfffffffffffffff8）
    if (!test_imm(top.get(), "B_neg8",  2, 0xfe000ce3U, 0xfffffffffffffff8ULL)) return 1;

    // 4. U 型：lui x1, 0x80000  （RV64 规矩：bit31 是 1，高 32 位全补 1！）
    if (!test_imm(top.get(), "U_hi",    3, 0x800000b7U, 0xffffffff80000000ULL)) return 1;

    // 5. J 型：jal x1, +16      （+16 的十六进制是 0x10）
    if (!test_imm(top.get(), "J_pos16", 4, 0x010000efU, 0x0000000000000010ULL)) return 1;

    top->final();
    std::printf("All imm_gen tests PASSED!\n");
    return 0;
}