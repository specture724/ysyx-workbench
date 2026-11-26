#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>

#include "consts.hpp"
#include "pmem.hpp"
#include "clk.hpp"

std::array<uint32_t, PMEM_WORDS> pmem;
bool pmem_written = false;
uint32_t pmem_write_addr = 0;
bool pmem_mmio_read = false;
uint32_t pmem_mmio_addr = 0;
uint32_t pmem_mmio_value = 0;

static int record_mmio_read(uint32_t addr, uint32_t value) {
    pmem_mmio_read = true;
    pmem_mmio_addr = addr;
    pmem_mmio_value = value;
    return static_cast<int>(value);
}

void pmem_init(const char *image_path) {
    std::ifstream image(image_path, std::ios::binary | std::ios::ate);
    if (!image) {
        std::fprintf(stderr, "cannot open image: %s\n", image_path);
        std::exit(EXIT_FAILURE);
    }
    const std::streamoff size = image.tellg();
    if (size <= 0 || static_cast<uint64_t>(size) > sizeof(pmem)) {
        std::fprintf(stderr, "invalid image size: %lld bytes (memory: %zu bytes)\n",
                     static_cast<long long>(size), sizeof(pmem));
        std::exit(EXIT_FAILURE);
    }

    pmem.fill(0);
    image.seekg(0);
    if (!image.read(reinterpret_cast<char *>(pmem.data()), size)) {
        std::fprintf(stderr, "cannot read image: %s\n", image_path);
        std::exit(EXIT_FAILURE);
    }
    std::printf("loaded %s: %lld bytes at 0x%08x\n", image_path,
                static_cast<long long>(size), RESET_PC);
}

extern "C" int pmem_read(int raddr) {
    const uint32_t addr = static_cast<uint32_t>(raddr);
    if (addr == 0x10000004) {
        return record_mmio_read(addr, (rand() & 0x7) == 0 ? 1 : 0);
    }
    if (addr == 0x20000000) {
        return record_mmio_read(addr, static_cast<uint32_t>(get_time()));
    }
    if (addr == 0x20000004) {
        return record_mmio_read(addr, static_cast<uint32_t>(get_time() >> 32));
    }
    const uint32_t index = (addr - RESET_PC) >> 2;
    if (index >= PMEM_WORDS) {
        std::fprintf(stderr, "pmem_read: address 0x%08x out of range\n", addr);
        std::exit(EXIT_FAILURE);
    }
    return static_cast<int>(pmem[index]);
}

extern "C" void pmem_write(int waddr, int wdata, signed char wmask) {
    const uint32_t addr = static_cast<uint32_t>(waddr);
    if (addr == 0x10000000) { // UART device
        fputc(wdata & 0xff, stderr);
        return;
    }
    const uint32_t index = (addr - RESET_PC) >> 2;
    if (index >= PMEM_WORDS) {
        std::fprintf(stderr, "pmem_write: address 0x%08x out of range\n", addr);
        std::exit(EXIT_FAILURE);
    }
    pmem_written = true;
    pmem_write_addr = addr & ~3u;

    const uint8_t m = static_cast<uint8_t>(wmask);
    uint32_t mask = 0;
    for (int i = 0; i < 4; i++) {
        if (m & (1u << i))
            mask |= 0xFFu << (8 * i);
    }

    pmem[index] = (pmem[index] & ~mask) |
                  (static_cast<uint32_t>(wdata) & mask);
}
