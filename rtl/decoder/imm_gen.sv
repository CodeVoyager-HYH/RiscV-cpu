module imm_gen (
    // 告诉 Verilator：最低 7 位 inst[6:0] 是操作码，这个模块故意不用它
    /* verilator lint_off UNUSEDSIGNAL */
    input  logic [31:0] inst,     // 原始 32 位指令
    /* verilator lint_on UNUSEDSIGNAL */
    input  logic [2:0]  imm_sel,  // 选择哪种立即数格式（0~4）
    output logic [63:0] imm_out   // 扩展后的 64 位立即数
);

    localparam logic [2:0] IMM_I = 3'd0; // addi / ld / jalr 等
    localparam logic [2:0] IMM_S = 3'd1; // sd / sw / sb 等
    localparam logic [2:0] IMM_B = 3'd2; // beq / bne / blt 等
    localparam logic [2:0] IMM_U = 3'd3; // lui / auipc
    localparam logic [2:0] IMM_J = 3'd4; // jal

    always_comb begin
        imm_out = 64'd0;

        case (imm_sel)
            // I 型：inst[31:20] 共 12 位 -> 前面复制 52 个符号位（52+12=64）
            IMM_I: imm_out = {{52{inst[31]}},inst[31:20]};

            // S 型：inst[31:25](7位) + inst[11:7](5位) = 12位 -> 前面复制 52 个符号位（52+7+5=64）
            IMM_S: imm_out = {{52{inst[31]}},inst[31:25],inst[11:7]};

            // B 型：12 位 + 最低位补 1'b0 -> 前面复制 51 个符号位（51+1+1+6+4+1=64）
            IMM_B: imm_out = {{51{inst[31]}}, inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};

            // U 型：inst[31:12](20位) 放中间，低 12 位补 0，高 32 位符号扩展（32+20+12=64）
            IMM_U: imm_out = {{32{inst[31]}}, inst[31:12], 12'd0};

            // J 型：20 位 + 最低位补 1'b0 -> 前面复制 43 个符号位（43+1+8+1+10+1=64）
            IMM_J: imm_out = {{43{inst[31]}}, inst[31], inst[19:12], inst[20], inst[30:21], 1'b0};

            default: imm_out = 64'd0;
        endcase
    end

endmodule
