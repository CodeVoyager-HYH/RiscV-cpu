module decoder (
    // v1 先只用部分位，告诉 Verilator 没用到的位先别报警
    /* verilator lint_off UNUSEDSIGNAL */
    input  logic [31:0] inst,           // 原始 32 位指令
    /* verilator lint_on UNUSEDSIGNAL */

    output logic [4:0]  rs1_addr,       // 直接连 regfile.rs1_addr
    output logic [4:0]  rs2_addr,       // 直接连 regfile.rs2_addr
    output logic [4:0]  rd_addr,        // 直接连 regfile.rd_addr
    output logic        reg_wen,        // 1 = 把结果写回 regfile
    output logic        alu_src_b_imm,  // ALU 的 b 输⼊：0=rs2_data，1=imm_out
    output logic        is_lui,         // 1 = LUI 指令（ALU 的 a 输⼊强行给 0）
    output logic [2:0]  imm_sel,        // 直接连 imm_gen.imm_sel
    output logic [3:0]  alu_op          // 直接连 alu.alu_op
);

    // 3 类指令的 opcode
    localparam logic [6:0] OP_IMM = 7'b0010011; // addi, xori, srai ...
    localparam logic [6:0] OP_REG = 7'b0110011; // add, sub, xor, sra ...
    localparam logic [6:0] OP_LUI = 7'b0110111; // lui

    // 与 alu.sv 一致的运算编号
    localparam logic [3:0] ALU_ADD  = 4'd0;
    localparam logic [3:0] ALU_SUB  = 4'd1;
    localparam logic [3:0] ALU_SLL  = 4'd2;
    localparam logic [3:0] ALU_SLT  = 4'd3;
    localparam logic [3:0] ALU_SLTU = 4'd4;
    localparam logic [3:0] ALU_XOR  = 4'd5;
    localparam logic [3:0] ALU_SRL  = 4'd6;
    localparam logic [3:0] ALU_SRA  = 4'd7;
    localparam logic [3:0] ALU_OR   = 4'd8;
    localparam logic [3:0] ALU_AND  = 4'd9;

    // 与 imm_gen.sv 一致的立即数格式编号
    localparam logic [2:0] IMM_I = 3'd0;
    localparam logic [2:0] IMM_U = 3'd3;

    // 把指令“切蛋糕”拆出各个字段
    logic [6:0] opcode;
    logic [2:0] funct3;
    logic       bit30;

    assign opcode   = inst[6:0];
    assign funct3   = inst[14:12];
    assign bit30    = inst[30];
    assign rd_addr  = inst[11:7];
    assign rs1_addr = inst[19:15];
    assign rs2_addr = inst[24:20];

    always_comb begin
        // 默认全部清零，安全兜底
        reg_wen       = 1'b0;
        alu_src_b_imm = 1'b0;
        is_lui        = 1'b0;
        imm_sel       = IMM_I;
        alu_op        = ALU_ADD;

        case (opcode)
            OP_IMM: begin
                reg_wen       = 1'b1;
                alu_src_b_imm = 1'b1;
                imm_sel       = IMM_I;
                case (funct3)
                    3'b000: alu_op = ALU_ADD;                         // addi
                    3'b001: alu_op = ALU_SLL;                         // slli
                    3'b010: alu_op = ALU_SLT;                         // slti
                    3'b011: alu_op = ALU_SLTU;                        // sltiu
                    3'b100: alu_op = ALU_XOR;                         // xori
                    3'b101: alu_op = bit30 ? ALU_SRA : ALU_SRL;       // srai / srli
                    3'b110: alu_op = ALU_OR;                          // ori
                    3'b111: alu_op = ALU_AND;                         // andi
                    default: alu_op = ALU_ADD;
                endcase
            end

            OP_REG: begin
                reg_wen       = 1'b1;
                alu_src_b_imm = 1'b0;
                case (funct3)
                    3'b000: alu_op = bit30 ? ALU_SUB : ALU_ADD;
                    3'b001: alu_op = ALU_SLL;                         // sll
                    3'b010: alu_op = ALU_SLT;                         // slt
                    3'b011: alu_op = ALU_SLTU;                        // sltu
                    3'b100: alu_op = ALU_XOR;                         // xor
                    3'b101: alu_op = bit30 ? ALU_SRA : ALU_SRL;       // sra / srl
                    3'b110: alu_op = ALU_OR;                          // or
                    3'b111: alu_op = ALU_AND;                         // and
                    default: alu_op = ALU_ADD;
                endcase
            end

            OP_LUI: begin
                reg_wen       = 1'b1;
                alu_src_b_imm = 1'b1;
                is_lui        = 1'b1;
                imm_sel       = IMM_U;
                alu_op        = ALU_ADD;
            end

            default: begin
                reg_wen = 1'b0;
            end
        endcase
    end

endmodule
