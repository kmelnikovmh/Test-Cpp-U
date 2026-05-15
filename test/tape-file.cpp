#include <climits>
#include <iostream>
#include <string>
#include <vector>

#include "test-utils.hpp"

namespace {

void print_usage() {
    std::cout
        << "Usage:\n"
        << "  tape-file make-binary <output_binary> <int> [<int> ...]\n"
        << "  tape-file read-binary <input_binary>\n";
}

int parse_int_arg(const std::string& arg) {
    size_t pos = 0;
    long long val = std::stoll(arg, &pos);
    if (pos != arg.size()) {
        throw std::runtime_error("Bad number: " + arg);
    }
    if (val < INT_MIN || val > INT_MAX) {
        throw std::runtime_error("Number is too big: " + arg);
    }
    return (int)val;
}

int run_read_binary(const std::string& inputPath) {
    auto values = test_support::read_binary_file(inputPath);
    for (size_t i = 0; i < values.size(); ++i) {
        if (i != 0) {
            std::cout << ' ';
        }
        std::cout << values[i];
    }
    std::cout << "\n";
    return 0;
}

int run_make_binary(int argc, char* argv[]) {
    if (argc < 4) {
        print_usage();
        return 1;
    }

    std::vector<int> values;
    for (int i = 3; i < argc; ++i) {
        values.push_back(parse_int_arg(argv[i]));
    }

    test_support::write_binary_file(argv[2], values);
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    try {
        std::string command = argv[1];

        if (command == "read-binary" && argc == 3) {
            return run_read_binary(argv[2]);
        }
        if (command == "make-binary") {
            return run_make_binary(argc, argv);
        }

        print_usage();
        return 1;
    } catch (const std::exception& e) {
        std::cout << e.what() << "\n";
        return 1;
    }
}
