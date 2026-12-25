module cpu_top (
    input  logic        clk,
    input  logic        rst_n,

    // 指令接口：CPU 报出当前 pc_out，外部把对应的 32 位指令 inst 喂进来
    output logic [63:0] pc_out,
    input  logic [31:0] inst,

    // 观察口（方便 C++ 测试程序打印每条指令写了什么结果）
    output logic        dbg_wb_wen,
    output logic [4:0]  dbg_wb_rd,
    output logic [63:0] dbg_wb_data
);

    // ===== 内部连线（把 5 个模块串起来的导线） =====
    logic [4:0]  rs1_addr, rs2_addr, rd_addr;
    logic        reg_wen;
    logic        alu_src_b_imm;
    logic        is_lui;
    logic [2:0]  imm_sel;
    logic [3:0]  alu_op;

    logic [63:0] rs1_data, rs2_data;
    logic [63:0] imm_out;
    logic [63:0] alu_a, alu_b, alu_result;

    // ===== 1. 程序计数器（v1 先一直顺序 +4） =====
    pc u_pc (
        .clk       (clk),
        .rst_n     (rst_n),
        .pc_en     (1'b1),
        .jump_en   (1'b0),
        .jump_addr (64'd0),
        .pc_out    (pc_out)
    );

    // ===== 2. 指令译码器 =====
    decoder u_decoder (
        .inst          (inst),
        .rs1_addr      (rs1_addr),
        .rs2_addr      (rs2_addr),
        .rd_addr       (rd_addr),
        .reg_wen       (reg_wen),
        .alu_src_b_imm (alu_src_b_imm),
        .is_lui        (is_lui),
        .imm_sel       (imm_sel),
        .alu_op        (alu_op)
    );

    // ===== 3. 立即数生成器 =====
    imm_gen u_imm_gen (
        .inst    (inst),
        .imm_sel (imm_sel),
        .imm_out (imm_out)
    );

    // ===== 4. 32×64 寄存器堆 =====
    regfile u_regfile (
        .clk      (clk),
        .rst_n    (rst_n),
        .rs1_addr (rs1_addr),
        .rs1_data (rs1_data),
        .rs2_addr (rs2_addr),
        .rs2_data (rs2_data),
        .wen      (reg_wen),
        .rd_addr  (rd_addr),
        .rd_data  (alu_result)
    );

    // ===== 5. 两个“二选一开关” + ALU =====
    assign alu_a = (is_lui == 1'b1)? 64'b0 :rs1_data; 
    assign alu_b = (alu_src_b_imm == 1'b1)? imm_out :rs2_data;

    alu u_alu (
        .a      (alu_a),
        .b      (alu_b),
        .alu_op (alu_op),
        .result (alu_result)
    );

    // ===== 6. 接出观察口 =====
    assign dbg_wb_wen  = reg_wen;
    assign dbg_wb_rd   = rd_addr;
    assign dbg_wb_data = alu_result;

endmodule
