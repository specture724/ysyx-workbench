interface SimpleBus
    import pkg::*;
(
    input logic clk
);
    logic [XLEN-1:0] raddr;
    logic [XLEN-1:0] rdata;

    modport master (output raddr, input rdata);
    modport slave (input clk, input raddr, output rdata);
endinterface
