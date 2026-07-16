#include "rubiks_cube/core.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using rubiks::AppOptions;
using rubiks::ColorBlock;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void test_grid_assignment() {
    std::vector<ColorBlock> blocks;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            ColorBlock block;
            block.center = cv::Point2f(20.0F + col * 100.0F, 30.0F + row * 90.0F);
            blocks.push_back(block);
        }
    }

    require(rubiks::assignToGrid(blocks), "complete face should be assigned");
    for (int index = 0; index < 9; ++index) {
        require(blocks[index].row == index / 3, "row assignment mismatch");
        require(blocks[index].col == index % 3, "column assignment mismatch");
    }
}

void test_grid_assignment_rejects_incomplete_face() {
    std::vector<ColorBlock> blocks(8);
    require(!rubiks::assignToGrid(blocks), "incomplete face must be rejected");
    for (const auto& block : blocks) {
        require(block.row == -1, "rejected block row must stay invalid");
        require(block.col == -1, "rejected block column must stay invalid");
    }
}

void test_argument_parsing() {
    const std::vector<std::string> args = {
        "rubiks_cube_recognition", "--input", "sample-input", "--output", "sample-output",
        "--show"
    };
    AppOptions options;
    std::string error;
    require(rubiks::parseArguments(args, options, error), "valid arguments should parse");
    require(options.input_directory == std::filesystem::path("sample-input"), "input mismatch");
    require(options.output_directory == std::filesystem::path("sample-output"), "output mismatch");
    require(options.show_windows, "--show should enable windows");
}

void test_argument_parsing_rejects_unknown_option() {
    AppOptions options;
    std::string error;
    require(!rubiks::parseArguments({"app", "--unknown"}, options, error), "unknown option must fail");
    require(!error.empty(), "unknown option should explain the failure");
}

int main() {
    try {
        test_grid_assignment();
        test_grid_assignment_rejects_incomplete_face();
        test_argument_parsing();
        test_argument_parsing_rejects_unknown_option();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "test failure: " << error.what() << '\n';
        return 1;
    }
}
