module top
    import pkg::*;
(
    input  logic             clk,
    input  logic             rst,
    output logic [XLEN-1:0]  pc,
    output logic [XLEN-1:0]  inst,
    output logic             inst_valid
);
    import "DPI-C" function void ebreak_handler();
    import "DPI-C" function void invalid_instruction_handler(input int pc, input int inst);

    logic [XLEN-1:0] pc_reg;
    logic [XLEN-1:0] pc_next;
    pkg::decode_t    dec;

    always_ff @(posedge clk) begin
        if (rst)                pc_reg <= RESET_PC;
        else if (inst_valid && !dec.ebreak) pc_reg <= pc_next;
    end

    always_ff @(posedge clk) begin : ebreak_and_invalid_handler
        if (!rst && inst_valid && !dec.valid && !dec.ebreak)
            invalid_instruction_handler(pc_reg, inst);
        if (!rst && inst_valid && dec.ebreak) begin
            ebreak_handler();
            $finish;
        end
    end

    logic [XLEN-1:0] inst_if;
    SimpleBus imem_bus(clk);

    ifu u_ifu (
        .clk        (clk),
        .rst        (rst),
        .pc         (pc_reg),
        .inst       (inst_if),
        .inst_valid (inst_valid),
        .bus        (imem_bus.master)
    );

    simple_bus_mem u_imem (
        .rst (rst),
        .bus (imem_bus.slave)
    );

    assign pc = pc_reg;
    assign inst = inst_if;

    idu u_idu (
        .instr   (inst_if),
        .dec_out (dec)
    );

    logic [XLEN-1:0]       rs1_data;
    logic [XLEN-1:0]       rs2_data;
    logic                  rf_wen;
    logic [REG_ADDR_W-1:0] rf_waddr;
    logic [XLEN-1:0]       rf_wdata;

    RegisterFile u_rf (
        .clk    (clk),
        .rst    (rst),
        .wdata  (rf_wdata),
        .waddr  (rf_waddr),
        .wen    (rf_wen && inst_valid),
        .raddr1 (dec.rs1_addr),
        .raddr2 (dec.rs2_addr),
        .rdata1 (rs1_data),
        .rdata2 (rs2_data)
    );

    logic [XLEN-1:0] alu_a;
    logic [XLEN-1:0] alu_b;
    logic [XLEN-1:0] alu_out;

    always_comb begin : alu_src_mux
        unique case (dec.alu_src_a)
            ALU_SRC_RS1: alu_a = rs1_data;
            ALU_SRC_RS2: alu_a = rs2_data;
            ALU_SRC_IMM: alu_a = dec.imm;
            ALU_SRC_PC:  alu_a = pc_reg;
            default:     alu_a = '0;
        endcase
        unique case (dec.alu_src_b)
            ALU_SRC_RS1: alu_b = rs1_data;
            ALU_SRC_RS2: alu_b = rs2_data;
            ALU_SRC_IMM: alu_b = dec.imm;
            ALU_SRC_PC:  alu_b = pc_reg;
            default:     alu_b = '0;
        endcase
    end

    exu u_exu (
        .a      (alu_a),
        .b      (alu_b),
        .alu_op (dec.alu_op),
        .out    (alu_out)
    );

    logic [XLEN-1:0] jalr_target;
    assign jalr_target = {alu_out[XLEN-1:1], 1'b0};

    always_comb begin : Update_PC
        if (dec.jump)
            pc_next = jalr_target;
        else
            pc_next = pc_reg + 32'd4;
    end

    logic [XLEN-1:0] wb_data;

    always_comb begin : wb_mux
        unique case (dec.wb_sel)
            WB_ALU:     wb_data = alu_out;
            WB_PC:      wb_data = pc_reg + 32'd4;
            WB_MEM:     wb_data = mem_rdata;
            WB_IMM:     wb_data = dec.imm;
            default:    wb_data = '0;
        endcase
    end

    wbu u_wbu (
        .dec      (dec),
        .result   (wb_data),
        .rf_wen   (rf_wen),
        .rf_waddr (rf_waddr),
        .rf_wdata (rf_wdata)
    );

    logic [XLEN-1:0] mem_rdata_raw, mem_wdata, mem_rdata;
    logic [7:0] wmask;

    pmem u_pmem(
        .clk(clk),
        .wmask(wmask),
        .ren(!rst && inst_valid && dec.mem_re),
        .wen(!rst && inst_valid && dec.mem_we),
        .raddr(alu_out),
        .waddr(alu_out),
        .wdata(mem_wdata),
        .rdata(mem_rdata_raw)
    );

    lsu u_lsu(
        .dec(dec),
        .raddr(alu_out),
        .mem_data(mem_rdata_raw),
        .store_data(rs2_data),
        .wdata(mem_wdata),
        .rdata(mem_rdata),
        .wmask(wmask)
    );
endmodule
