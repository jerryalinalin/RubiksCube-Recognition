#include "rubiks_cube/core.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <map>
#include <system_error>

namespace rubiks {
namespace {

constexpr double kMinimumContourArea = 15000.0;
constexpr double kMaximumContourArea = 150000.0;

void drawDashedContour(
    cv::Mat& image,
    const std::vector<cv::Point>& contour,
    const cv::Scalar& color
) {
    constexpr int segments = 8;
    constexpr int thickness = 5;
    if (contour.size() < 2) {
        return;
    }
    for (std::size_t index = 0; index < contour.size(); ++index) {
        const cv::Point first = contour[index];
        const cv::Point second = contour[(index + 1) % contour.size()];
        for (int segment = 0; segment < segments; ++segment) {
            const float start_ratio = static_cast<float>(segment) / segments;
            const float end_ratio = static_cast<float>(segment + 0.5) / segments;
            const cv::Point start = first + (second - first) * start_ratio;
            const cv::Point end = first + (second - first) * end_ratio;
            cv::line(image, start, end, color, thickness, cv::LINE_AA);
        }
    }
}

cv::Scalar colorForCode(
    char code,
    const std::map<char, cv::Scalar>& colors
) {
    const auto found = colors.find(code);
    return found == colors.end() ? cv::Scalar(128, 128, 128) : found->second;
}

bool saveImage(const std::filesystem::path& path, const cv::Mat& image) {
    if (!cv::imwrite(path.string(), image)) {
        std::cerr << "无法保存图像：" << path << '\n';
        return false;
    }
    return true;
}

}  // namespace

std::string usage() {
    return
        "RubiksCubeRecognition\n"
        "用法：\n"
        "  rubiks_cube_recognition [--input DIR] [--output DIR] [--show|--headless]\n\n"
        "选项：\n"
        "  --input DIR   包含 cubeface1.jpg ... cubeface6.jpg 的目录\n"
        "  --output DIR  结果输出目录\n"
        "  --show        显示每个结果窗口并等待按键\n"
        "  --headless    不显示窗口（默认）\n"
        "  --help        显示帮助\n";
}

bool parseArguments(
    const std::vector<std::string>& arguments,
    AppOptions& options,
    std::string& error
) {
    for (std::size_t index = 1; index < arguments.size(); ++index) {
        const std::string& argument = arguments[index];
        if (argument == "--input" || argument == "--output") {
            if (index + 1 >= arguments.size()) {
                error = argument + " 缺少目录参数";
                return false;
            }
            const std::filesystem::path value = arguments[++index];
            if (value.empty()) {
                error = argument + " 目录不能为空";
                return false;
            }
            if (argument == "--input") {
                options.input_directory = value;
            } else {
                options.output_directory = value;
            }
        } else if (argument == "--show") {
            options.show_windows = true;
        } else if (argument == "--headless") {
            options.show_windows = false;
        } else if (argument == "--help" || argument == "-h") {
            options.show_help = true;
        } else {
            error = "未知选项：" + argument;
            return false;
        }
    }
    return true;
}

bool assignToGrid(std::vector<ColorBlock>& blocks) {
    for (auto& block : blocks) {
        block.row = -1;
        block.col = -1;
    }
    if (blocks.size() != 9) {
        return false;
    }

    std::sort(blocks.begin(), blocks.end(), [](const ColorBlock& left, const ColorBlock& right) {
        return left.center.y < right.center.y;
    });
    for (int row = 0; row < 3; ++row) {
        auto first = blocks.begin() + row * 3;
        auto last = first + 3;
        std::sort(first, last, [](const ColorBlock& left, const ColorBlock& right) {
            return left.center.x < right.center.x;
        });
        for (int col = 0; col < 3; ++col) {
            blocks[static_cast<std::size_t>(row * 3 + col)].row = row;
            blocks[static_cast<std::size_t>(row * 3 + col)].col = col;
        }
    }
    return true;
}

CubeFaceAnalyzer::CubeFaceAnalyzer()
    : color_table_({
          {{0, 146, 92}, {94, 187, 155}, "Red", cv::Scalar(0, 0, 255), 'R'},
          {{139, 80, 146}, {255, 111, 255}, "Yellow", cv::Scalar(0, 255, 255), 'Y'},
          {{82, 42, 0}, {177, 101, 169}, "Green", cv::Scalar(0, 255, 0), 'G'},
          {{0, 0, 0}, {255, 255, 94}, "Blue", cv::Scalar(255, 0, 0), 'B'},
          {{160, 127, 90}, {226, 177, 110}, "White", cv::Scalar(255, 255, 255), 'W'},
          {{87, 158, 106}, {163, 255, 172}, "Pink", cv::Scalar(203, 192, 255), 'P'},
      }) {}

std::vector<ColorBlock> CubeFaceAnalyzer::analyze(
    const cv::Mat& image,
    cv::Mat& annotated
) const {
    annotated = image.clone();
    cv::Mat lab_image;
    cv::cvtColor(image, lab_image, cv::COLOR_BGR2Lab);
    std::vector<ColorBlock> blocks;

    for (const auto& color : color_table_) {
        cv::Mat mask;
        cv::inRange(lab_image, color.minimum, color.maximum, mask);
        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 2);

        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        for (const auto& contour : contours) {
            const double area = cv::contourArea(contour);
            if (area < kMinimumContourArea || area > kMaximumContourArea) {
                continue;
            }
            const cv::Moments moments = cv::moments(contour);
            if (std::abs(moments.m00) < 1e-9) {
                continue;
            }

            std::vector<cv::Point> approximation;
            const double perimeter = cv::arcLength(contour, true);
            cv::approxPolyDP(contour, approximation, 0.002 * perimeter, true);
            if (approximation.empty()) {
                continue;
            }

            ColorBlock block;
            block.center = cv::Point2f(
                static_cast<float>(moments.m10 / moments.m00),
                static_cast<float>(moments.m01 / moments.m00)
            );
            block.color_name = color.name;
            block.display_color = color.display_color;
            block.bounding_box = cv::boundingRect(approximation);
            block.area = area;
            blocks.push_back(block);

            drawDashedContour(annotated, approximation, color.display_color);
            const int label_y = std::max(20, block.bounding_box.y - 5);
            cv::putText(
                annotated,
                color.name,
                cv::Point(block.bounding_box.x, label_y),
                cv::FONT_HERSHEY_SIMPLEX,
                0.8,
                cv::Scalar(255, 255, 255),
                2
            );
        }
    }

    assignToGrid(blocks);
    return blocks;
}

std::optional<ColorMatrix> CubeFaceAnalyzer::createColorMatrix(
    const std::vector<ColorBlock>& blocks
) const {
    if (blocks.size() != 9) {
        return std::nullopt;
    }
    ColorMatrix matrix{};
    for (auto& row : matrix) {
        row.fill(' ');
    }
    for (const auto& block : blocks) {
        if (block.row < 0 || block.row >= 3 || block.col < 0 || block.col >= 3) {
            return std::nullopt;
        }
        char code = ' ';
        for (const auto& color : color_table_) {
            if (color.name == block.color_name) {
                code = color.code;
                break;
            }
        }
        char& cell = matrix[static_cast<std::size_t>(block.row)][static_cast<std::size_t>(block.col)];
        if (code == ' ' || cell != ' ') {
            return std::nullopt;
        }
        cell = code;
    }
    return matrix;
}

std::map<char, cv::Scalar> CubeFaceAnalyzer::colorCodeMap() const {
    std::map<char, cv::Scalar> result;
    for (const auto& color : color_table_) {
        result[color.code] = color.display_color;
    }
    return result;
}

cv::Mat CubeVisualizer::drawStandardFace(
    const ColorMatrix& matrix,
    const std::map<char, cv::Scalar>& colors,
    const std::string& face_name
) const {
    constexpr int margin = 10;
    constexpr int label_height = 25;
    cv::Mat image(
        kBlockSize * 3 + margin * 2 + label_height,
        kBlockSize * 3 + margin * 2,
        CV_8UC3,
        cv::Scalar(240, 240, 240)
    );
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            const char code = matrix[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
            const cv::Rect rectangle(
                margin + col * kBlockSize,
                margin + row * kBlockSize,
                kBlockSize,
                kBlockSize
            );
            cv::rectangle(image, rectangle, colorForCode(code, colors), cv::FILLED);
            cv::rectangle(image, rectangle, cv::Scalar(50, 50, 50), 2);
            cv::putText(
                image,
                std::string(1, code),
                cv::Point(rectangle.x + kBlockSize / 3, rectangle.y + 2 * kBlockSize / 3),
                cv::FONT_HERSHEY_SIMPLEX,
                0.7,
                cv::Scalar(0, 0, 0),
                2
            );
        }
    }
    cv::putText(
        image,
        face_name,
        cv::Point(margin, image.rows - 5),
        cv::FONT_HERSHEY_SIMPLEX,
        0.6,
        cv::Scalar(0, 0, 0),
        2
    );
    return image;
}

cv::Mat CubeVisualizer::drawCubeNet(
    const std::array<ColorMatrix, 6>& matrices,
    const std::map<char, cv::Scalar>& colors
) const {
    constexpr int margin = 10;
    const int face_size = kBlockSize * 3;
    cv::Mat image(
        3 * (face_size + margin) + margin,
        4 * (face_size + margin) + margin,
        CV_8UC3,
        cv::Scalar(240, 240, 240)
    );
    const std::array<cv::Point, 6> positions = {
        cv::Point(1, 0), cv::Point(0, 1), cv::Point(1, 1),
        cv::Point(2, 1), cv::Point(3, 1), cv::Point(1, 2)
    };
    const std::array<std::string, 6> labels = {"Up", "Left", "Front", "Right", "Back", "Down"};

    for (std::size_t face = 0; face < matrices.size(); ++face) {
        const int origin_x = margin + positions[face].x * (face_size + margin);
        const int origin_y = margin + positions[face].y * (face_size + margin);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                const char code = matrices[face][static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
                const cv::Rect rectangle(
                    origin_x + col * kBlockSize,
                    origin_y + row * kBlockSize,
                    kBlockSize,
                    kBlockSize
                );
                cv::rectangle(image, rectangle, colorForCode(code, colors), cv::FILLED);
                cv::rectangle(image, rectangle, cv::Scalar(50, 50, 50), 2);
                cv::putText(
                    image,
                    std::string(1, code),
                    cv::Point(rectangle.x + kBlockSize / 4, rectangle.y + 3 * kBlockSize / 4),
                    cv::FONT_HERSHEY_SIMPLEX,
                    0.5,
                    cv::Scalar(0, 0, 0),
                    1
                );
            }
        }
        cv::putText(
            image,
            labels[face],
            cv::Point(origin_x + 5, std::max(15, origin_y - 5)),
            cv::FONT_HERSHEY_SIMPLEX,
            0.6,
            cv::Scalar(0, 0, 0),
            2
        );
    }
    return image;
}

cv::Mat CubeVisualizer::createComparison(
    const cv::Mat& annotated,
    const cv::Mat& standard
) const {
    cv::Mat resized_annotated;
    cv::Mat resized_standard;
    cv::resize(annotated, resized_annotated, cv::Size(400, 400));
    cv::resize(standard, resized_standard, cv::Size(400, 400));
    cv::Mat combined(400, 800, CV_8UC3, cv::Scalar(240, 240, 240));
    resized_annotated.copyTo(combined(cv::Rect(0, 0, 400, 400)));
    resized_standard.copyTo(combined(cv::Rect(400, 0, 400, 400)));
    return combined;
}

int run(const AppOptions& options) {
    const std::array<std::string, 6> filenames = {
        "cubeface1.jpg", "cubeface2.jpg", "cubeface3.jpg",
        "cubeface4.jpg", "cubeface5.jpg", "cubeface6.jpg"
    };
    const std::array<std::string, 6> face_names = {
        "Front", "Back", "Left", "Right", "Up", "Down"
    };
    const std::array<std::size_t, 6> net_order = {4, 2, 0, 3, 1, 5};

    std::error_code directory_error;
    std::filesystem::create_directories(options.output_directory, directory_error);
    if (directory_error) {
        std::cerr << "无法创建输出目录：" << options.output_directory << " ("
                  << directory_error.message() << ")\n";
        return 2;
    }

    CubeFaceAnalyzer analyzer;
    CubeVisualizer visualizer;
    const auto colors = analyzer.colorCodeMap();
    std::array<ColorMatrix, 6> matrices{};
    std::map<char, int> color_counts;

    for (std::size_t index = 0; index < filenames.size(); ++index) {
        const std::filesystem::path input_path = options.input_directory / filenames[index];
        const cv::Mat image = cv::imread(input_path.string());
        if (image.empty()) {
            std::cerr << "无法加载输入图像：" << input_path << '\n';
            return 3;
        }

        cv::Mat annotated;
        const std::vector<ColorBlock> blocks = analyzer.analyze(image, annotated);
        const auto matrix = analyzer.createColorMatrix(blocks);
        if (!matrix) {
            std::cerr << face_names[index] << " 面检测到 " << blocks.size()
                      << " 个候选色块，必须恰好为 9 个；停止生成展开图。\n";
            return 4;
        }
        matrices[index] = *matrix;
        for (const auto& row : *matrix) {
            for (char code : row) {
                ++color_counts[code];
            }
        }

        const cv::Mat standard = visualizer.drawStandardFace(*matrix, colors, face_names[index]);
        const cv::Mat comparison = visualizer.createComparison(annotated, standard);
        if (!saveImage(options.output_directory / ("processed_" + face_names[index] + ".jpg"), annotated)
            || !saveImage(options.output_directory / ("standard_" + face_names[index] + ".jpg"), standard)
            || !saveImage(options.output_directory / ("comparison_" + face_names[index] + ".jpg"), comparison)) {
            return 5;
        }

        std::cout << face_names[index] << "：检测到 9 个色块\n";
        if (options.show_windows) {
            cv::imshow("Face - " + face_names[index], comparison);
            cv::waitKey(0);
            cv::destroyAllWindows();
        }
    }

    for (const auto& color : colors) {
        if (color_counts[color.first] != 9) {
            std::cerr << "颜色 " << color.first << " 检测到 " << color_counts[color.first]
                      << " 个色块，期望 9 个；停止生成展开图。\n";
            return 6;
        }
    }

    std::array<ColorMatrix, 6> ordered_matrices{};
    for (std::size_t index = 0; index < net_order.size(); ++index) {
        ordered_matrices[index] = matrices[net_order[index]];
    }
    const cv::Mat cube_net = visualizer.drawCubeNet(ordered_matrices, colors);
    if (!saveImage(options.output_directory / "cube_net.jpg", cube_net)) {
        return 5;
    }
    if (options.show_windows) {
        cv::imshow("Cube net", cube_net);
        cv::waitKey(0);
        cv::destroyAllWindows();
    }
    std::cout << "处理完成，结果保存在：" << options.output_directory << '\n';
    return 0;
}

}  // namespace rubiks
