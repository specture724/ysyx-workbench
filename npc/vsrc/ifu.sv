module ifu 
    import pkg::*;
(
    input  logic           clk,
    input  logic           rst,
    input  logic [XLEN-1:0] pc,
    output logic [XLEN-1:0] inst
);
    logic [XLEN-1:0] imem_rdata;

    pmem u_imem (
        .clk   (clk),
        .wmask (8'h00),
        .ren   (!rst),
        .wen   (1'b0),
        .raddr (pc),
        .waddr ('0),
        .wdata ('0),
        .rdata (imem_rdata)
    );

    assign inst = rst ? 32'h00000013 : imem_rdata;
endmodule
