#ifndef PMEM_HPP
#define PMEM_HPP

#include <array>
#include <cstdint>

#include "consts.hpp"

extern std::array<uint32_t, PMEM_WORDS> pmem;

void pmem_init(const char *image_path);
extern bool pmem_written;
extern uint32_t pmem_write_addr;
extern bool pmem_mmio_read;
extern uint32_t pmem_mmio_addr;
extern uint32_t pmem_mmio_value;

extern "C" int  pmem_read(int addr);
extern "C" void pmem_write(int waddr, int wdata, signed char wmask);

#endif
