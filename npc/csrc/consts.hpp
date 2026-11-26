#ifndef CONSTS_HPP
#define CONSTS_HPP

#include <cstdint>

static constexpr uint32_t RESET_PC   = 0x80000000u;
static constexpr uint32_t PMEM_WORDS = 128 * 1024 * 1024 / sizeof(uint32_t);

#endif
