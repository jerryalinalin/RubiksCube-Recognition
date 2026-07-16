#include "rubiks_cube/core.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::vector<std::string> arguments;
    arguments.reserve(static_cast<std::size_t>(argc));
    for (int index = 0; index < argc; ++index) {
        arguments.emplace_back(argv[index]);
    }

    rubiks::AppOptions options;
    std::string error;
    if (!rubiks::parseArguments(arguments, options, error)) {
        std::cerr << "参数错误：" << error << "\n\n" << rubiks::usage();
        return 64;
    }
    if (options.show_help) {
        std::cout << rubiks::usage();
        return 0;
    }
    return rubiks::run(options);
}
