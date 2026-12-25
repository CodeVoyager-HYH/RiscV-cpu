module regfile (
    input  logic        clk,
    input  logic        rst_n,      // 低电平同步复位（0 时把所有寄存器清零）

    // 2 个读口（想同时读哪两个寄存器）
    input  logic [4:0]  rs1_addr,   // 读口 1 编号（0~31）
    output logic [63:0] rs1_data,   // 读口 1 读出来的 64 位数据
    input  logic [4:0]  rs2_addr,   // 读口 2 编号（0~31）
    output logic [63:0] rs2_data,   // 读口 2 读出来的 64 位数据

    // 1 个写口（想往哪个寄存器写什么数）
    input  logic        wen,        // 写使能（1 才允许写）
    input  logic [4:0]  rd_addr,    // 写入目标编号（0~31）
    input  logic [63:0] rd_data     // 要写入的 64 位数据
);

    // 32 个 64 位寄存器（x0 ~ x31）
    logic [63:0] regs [31:0];

    // 读逻辑：编号是 0 就永远给 0，否则给对应抽屉的值
    assign rs1_data = (rs1_addr == 5'd0) ? 64'd0 : regs[rs1_addr];
    assign rs2_data = (rs2_addr == 5'd0) ? 64'd0 : regs[rs2_addr];

    // 写逻辑：只在时钟上升沿干活
    always_ff @(posedge clk) begin
        if (!rst_n) begin
            // 复位：用 for 循环把 32 个寄存器全清零
            for (int i = 0; i < 32; i++) begin
                regs[i] <= 64'd0;
            end
        end else if (wen && (rd_addr != 5'd0)) begin
            regs[rd_addr] <= rd_data;
        end
    end

endmodule
