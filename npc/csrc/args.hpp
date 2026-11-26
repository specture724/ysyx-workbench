#ifndef ARGS_HPP
#define ARGS_HPP

struct Args {
    bool trace = false;
    bool difftest = false;
    const char *image_path = nullptr;
};

Args parse_args(int argc, char *argv[]);

#endif
