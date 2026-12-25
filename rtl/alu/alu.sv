module alu (
    input  logic [63:0] a,       // 第 1 个操作数
    input  logic [63:0] b,       // 第 2 个操作数
    input  logic [3:0]  alu_op,  // 运算类型编号（0~9）
    output logic [63:0] result   // 运算结果
);

    // 给每种运算起一个好读的名字（本质就是 4 位数字常量）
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

    always_comb begin
        result = 64'd0; // 默认值，防止生成锁存器

        case (alu_op)
            ALU_ADD:  result = a + b;
            ALU_SUB:  result = a - b;
            ALU_SLL:  result = a << b[5:0];
            ALU_SLT:  result = ($signed(a) < $signed(b)) ? 64'd1 : 64'd0;
            ALU_SLTU: result = (a < b) ? 64'd1 : 64'd0;
            ALU_XOR:  result = a ^ b;
            ALU_SRL:  result = a >> b[5:0];
            ALU_SRA:  result = $signed(a) >>> b[5:0];
            ALU_OR:   result = a | b;
            ALU_AND:  result = a & b;
            default:  result = 64'd0;
        endcase
    end

endmodule
