#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "verilated.h"
#include "Vtop.h"
#include "Vtop___024root.h"
#include "args.hpp"
#include "consts.hpp"
#include "pmem.hpp"

static Vtop *top = nullptr;
static bool hit_ebreak = false;

extern "C" void ebreak_handler() {
    hit_ebreak = true;
}

extern "C" void invalid_instruction_handler(int pc, int inst) {
    std::fprintf(stderr, "unsupported instruction 0x%08x at pc=0x%08x\n",
                 static_cast<uint32_t>(inst), static_cast<uint32_t>(pc));
    std::exit(EXIT_FAILURE);
}

static void dut_single_cycle() {
    top->clk = 0;
    top->eval();
    top->clk = 1;
    top->eval();
}

static void dut_reset(int cycles) {
    top->inst = NOP;
    top->rst = 1;
    for (int i = 0; i < cycles; i++)
        dut_single_cycle();
    top->rst = 0;
}

static void print_state(uint64_t cycle) {
    auto *root = top->rootp;
    std::printf("cycle %" PRIu64 ": pc=0x%08x inst=0x%08x  wen=%0d x%0d<=0x%08x\n",
                cycle,
                static_cast<unsigned>(top->pc),
                static_cast<unsigned>(top->inst),
                static_cast<unsigned>(root->top__DOT__rf_wen),
                static_cast<unsigned>(root->top__DOT__rf_waddr),
                static_cast<unsigned>(root->top__DOT__rf_wdata));
}

int main(int argc, char *argv[]) {
    const Args args = parse_args(argc, argv);

    Verilated::commandArgs(argc, argv);
    pmem_init(args.image_path);
    top = new Vtop;
    dut_reset(5);

    bool valid = true;
    uint64_t cycle = 0;
    while (!Verilated::gotFinish() && cycle < args.max_cycles) {
        if ((top->pc & 3u) != 0) {
            std::fprintf(stderr, "unaligned instruction address: 0x%08x\n",
                         static_cast<unsigned>(top->pc));
            valid = false;
            break;
        }
        top->clk = 0;
        top->inst = pmem_read(top->pc);
        top->eval();
        if (args.trace)
            print_state(cycle);
        dut_single_cycle();
        ++cycle;
    }

    const uint32_t pc = top->pc;
    const uint32_t code = top->rootp->top__DOT__u_rf__DOT__rf[10];
    const bool ok = valid && hit_ebreak && code == 0;
    if (hit_ebreak) {
        std::string status = !code ? "HIT GOOD TRAP" : "HIT BAD TRAP";
        std::printf("%s: pc=0x%08x, a0=0x%08x, cycles=%" PRIu64 "\n",
                    status.c_str(), pc, code, cycle);
    } else if (valid) {
        std::fprintf(stderr, "FAIL: no EBREAK within %" PRIu64
                     " cycles, pc=0x%08x\n", args.max_cycles, pc);
    }

    top->final();
    delete top;
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
