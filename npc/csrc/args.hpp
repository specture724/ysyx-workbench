#ifndef ARGS_HPP
#define ARGS_HPP

#include <cstdint>

struct Args {
    bool trace = false;
    bool difftest = false;
    uint64_t max_cycles = 10000000;
    const char *image_path = nullptr;
};

Args parse_args(int argc, char *argv[]);

#endif
