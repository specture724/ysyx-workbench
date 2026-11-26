#include <chrono>
#include "clk.hpp"

static std::chrono::steady_clock::time_point start_time;

void init_clk () {
    start_time = std::chrono::steady_clock::now();
}
unsigned long long get_time() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start_time).count();
}
