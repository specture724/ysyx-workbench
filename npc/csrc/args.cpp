#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <getopt.h>

#include "args.hpp"

static void usage(const char *program) {
    std::printf("Usage: %s [--trace] [--difftest] [--max-cycles N] IMAGE.bin\n", program);
}

Args parse_args(int argc, char *argv[]) {
    Args args;
    const option options[] = {
        {"trace", no_argument, nullptr, 't'},
        {"difftest", no_argument, nullptr, 'd'},
        {"max-cycles", required_argument, nullptr, 'n'},
        {"help", no_argument, nullptr, 'h'},
        {nullptr, 0, nullptr, 0},
    };
    int opt;
    while ((opt = getopt_long(argc, argv, "tdn:h", options, nullptr)) != -1) {
        switch (opt) {
        case 't':
            args.trace = true;
            break;
        case 'd':
            args.difftest = true;
            break;
        case 'n': {
            errno = 0;
            char *end = nullptr;
            const unsigned long long value = std::strtoull(optarg, &end, 10);
            if (errno != 0 || optarg[0] < '0' || optarg[0] > '9' ||
                *end != '\0' || value == 0) {
                std::fprintf(stderr, "invalid cycle limit: %s\n", optarg);
                std::exit(EXIT_FAILURE);
            }
            args.max_cycles = value;
            break;
        }
        case 'h':
            usage(argv[0]);
            std::exit(EXIT_SUCCESS);
        default:
            usage(argv[0]);
            std::exit(EXIT_FAILURE);
        }
    }
    if (optind != argc - 1 || argv[optind][0] == '\0') {
        usage(argv[0]);
        std::exit(EXIT_FAILURE);
    }
    args.image_path = argv[optind];
    return args;
}
