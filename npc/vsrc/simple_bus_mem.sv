module simple_bus_mem (
    input logic rst,
    SimpleBus.slave bus
);
    import "DPI-C" function int pmem_read(input int addr);
    
    always_ff @(posedge bus.clk) begin
        if (rst)
            bus.rdata <= '0;
        else
            bus.rdata <= pmem_read(bus.raddr);
    end
endmodule
