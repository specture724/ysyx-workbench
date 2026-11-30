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
#include "minirvEMU.h"
#include "clk.hpp"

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

static bool difftest_step(uint32_t pc, uint32_t inst) {
    const bool store = (inst & 0x7f) == 0x23;
    const uint32_t store_addr = (ref_get_regs()[(inst >> 15) & 31] +
        static_cast<uint32_t>((static_cast<int32_t>(inst) >> 25) * 32 + ((inst >> 7) & 31))) & ~3u;
    const bool store_ram = store && store_addr != 0x10000000;
    const uint32_t funct3 = (inst >> 12) & 7u;
    if ((inst & 0x7f) == 0x03 && (funct3 == 2 || funct3 == 4)) {
        const uint32_t load_addr = ref_get_regs()[(inst >> 15) & 31] +
            static_cast<uint32_t>(static_cast<int32_t>(inst) >> 20);
        if (load_addr == 0x10000004 || load_addr == 0x20000000 || load_addr == 0x20000004) {
            if (!pmem_mmio_read || pmem_mmio_addr != load_addr) {
                std::fprintf(stderr, "difftest pc=0x%08x: missing NPC MMIO read at 0x%08x\n", pc, load_addr);
                return false;
            }
            ref_set_mmio_read(load_addr, pmem_mmio_value);
        }
    }
    const bool ref_ebreak = ref_inst_cycle() != 0;
    bool match = true;
    if (ref_ebreak != hit_ebreak || ref_get_pc() != top->pc) {
        std::fprintf(stderr, "difftest pc=0x%08x inst=0x%08x: NPC pc=0x%08x ebreak=%d, emu pc=0x%08x ebreak=%d\n",
                     pc, inst, static_cast<uint32_t>(top->pc), hit_ebreak,
                     ref_get_pc(), ref_ebreak);
        match = false;
    }
    const uint32_t *regs = ref_get_regs();
    for (int i = 0; i < 32; ++i) {
        const uint32_t actual = top->rootp->top__DOT__u_rf__DOT__rf[i];
        if (actual != regs[i]) {
            std::fprintf(stderr, "difftest pc=0x%08x inst=0x%08x: x%d NPC=0x%08x emu=0x%08x\n",
                         pc, inst, i, actual, regs[i]);
            match = false;
        }
    }
    if (store_ram && (!pmem_written || pmem_write_addr != store_addr)) {
        std::fprintf(stderr, "difftest pc=0x%08x inst=0x%08x: NPC write=%d address=0x%08x, emu address=0x%08x\n",
                     pc, inst, pmem_written, pmem_write_addr, store_addr);
        match = false;
    }
    if (!store_ram && pmem_written) {
        std::fprintf(stderr, "difftest pc=0x%08x inst=0x%08x: unexpected NPC write at 0x%08x\n",
                     pc, inst, pmem_write_addr);
        match = false;
    }
    if (store_ram) {
        const uint32_t offset = store_addr - RESET_PC;
        const uint8_t *memory = ref_get_ram();
        for (uint32_t i = 0; i < 4; ++i) {
            const uint8_t actual = (pmem[offset / 4] >> (i * 8)) & 0xff;
            if (actual != memory[offset + i]) {
                std::fprintf(stderr, "difftest pc=0x%08x inst=0x%08x: memory[0x%08x] NPC=0x%02x emu=0x%02x\n",
                             pc, inst, store_addr + i, actual, memory[offset + i]);
                match = false;
            }
        }
    }
    return match;
}

int main(int argc, char *argv[]) {
    const Args args = parse_args(argc, argv);

    Verilated::commandArgs(argc, argv);
    pmem_init(args.image_path);
    if (args.difftest) {
        ref_configure_ram(RESET_PC, sizeof(pmem));
        ref_init();
        ref_load_ram(reinterpret_cast<const uint8_t *>(pmem.data()), sizeof(pmem), RESET_PC);
        ref_set_pc(RESET_PC);
    }
    top = new Vtop;
    dut_reset(5);
    init_clk();

    bool valid = true;
    uint64_t cycle = 0;
    while (!Verilated::gotFinish()) {
        if ((top->pc & 3u) != 0) {
            std::fprintf(stderr, "unaligned instruction address: 0x%08x\n",
                         static_cast<unsigned>(top->pc));
            valid = false;
            break;
        }
        const uint32_t pc = top->pc;
        pmem_written = false;
        pmem_mmio_read = false;
        top->clk = 0;
        top->eval();
        const uint32_t inst = top->inst;
        const bool inst_valid = top->inst_valid;
        if (args.trace && inst_valid)
            print_state(cycle);
        dut_single_cycle();
        ++cycle;
        if (args.difftest && inst_valid && !difftest_step(pc, inst)) {
            valid = false;
            break;
        }
    }

    const uint32_t pc = top->pc;
    const uint32_t code = top->rootp->top__DOT__u_rf__DOT__rf[10];
    const bool ok = valid && hit_ebreak && code == 0;
    if (valid && hit_ebreak) {
        std::string status = !code ? "HIT GOOD TRAP" : "HIT BAD TRAP";
        std::printf("%s: pc=0x%08x, a0=0x%08x, cycles=%" PRIu64 "\n",
                    status.c_str(), pc, code, cycle);
    } else if (valid) {
        std::fprintf(stderr, "FAIL: simulation ended without EBREAK, pc=0x%08x\n", pc);
    }

    top->final();
    delete top;
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
