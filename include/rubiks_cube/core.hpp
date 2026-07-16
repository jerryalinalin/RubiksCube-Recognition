#pragma once

#include <opencv2/core.hpp>

#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace rubiks {

struct ColorRange {
    cv::Scalar minimum;
    cv::Scalar maximum;
    std::string name;
    cv::Scalar display_color;
    char code;
};

struct ColorBlock {
    cv::Point2f center{};
    std::string color_name;
    cv::Scalar display_color{};
    cv::Rect bounding_box{};
    int row{-1};
    int col{-1};
    double area{0.0};
};

using ColorMatrix = std::array<std::array<char, 3>, 3>;

struct AppOptions {
    std::filesystem::path input_directory{"examples/input"};
    std::filesystem::path output_directory{"output"};
    bool show_windows{false};
    bool show_help{false};
};

std::string usage();
bool parseArguments(
    const std::vector<std::string>& arguments,
    AppOptions& options,
    std::string& error
);
bool assignToGrid(std::vector<ColorBlock>& blocks);

class CubeFaceAnalyzer {
public:
    CubeFaceAnalyzer();

    std::vector<ColorBlock> analyze(const cv::Mat& image, cv::Mat& annotated) const;
    std::optional<ColorMatrix> createColorMatrix(const std::vector<ColorBlock>& blocks) const;
    std::map<char, cv::Scalar> colorCodeMap() const;

private:
    std::vector<ColorRange> color_table_;
};

class CubeVisualizer {
public:
    cv::Mat drawStandardFace(
        const ColorMatrix& matrix,
        const std::map<char, cv::Scalar>& colors,
        const std::string& face_name
    ) const;
    cv::Mat drawCubeNet(
        const std::array<ColorMatrix, 6>& matrices,
        const std::map<char, cv::Scalar>& colors
    ) const;
    cv::Mat createComparison(const cv::Mat& annotated, const cv::Mat& standard) const;

private:
    static constexpr int kBlockSize = 60;
};

int run(const AppOptions& options);

}  // namespace rubiks
