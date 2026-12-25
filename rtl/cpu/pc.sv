module pc#(
    parameter logic [63:0] RESET_PC = 64'h8000_0000
)(
    input logic             clk,
    input logic             rst_n,
    input logic             pc_en,
    input logic             jump_en,
    input logic     [63:0]  jump_addr,
    output logic    [63:0]  pc_out
);

    always_ff @(posedge clk) begin
        if(!rst_n)  begin
            pc_out <= RESET_PC;
        end
        else if(pc_en) begin
            if(jump_en) begin
                pc_out <= jump_addr;
            end
            else begin
                pc_out <= pc_out + 64'd4;
            end
        end
    end

endmodule
