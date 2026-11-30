module ifu 
    import pkg::*;
(
    input  logic           clk,
    input  logic           rst,
    input  logic [XLEN-1:0] pc,
    output logic [XLEN-1:0] inst,
    output logic           inst_valid,
    SimpleBus.master       bus
);
    typedef enum logic { IDLE, WAIT_DATA } state_t;
    state_t state;

    assign bus.raddr = pc;
    assign inst = bus.rdata;
    assign inst_valid = !rst && state == WAIT_DATA;

    always_ff @(posedge clk) begin
        if (rst)
            state <= IDLE;
        else begin
            case (state)
                IDLE:      state <= WAIT_DATA;
                WAIT_DATA: state <= IDLE;
            endcase
        end
    end
endmodule
