# Rubiks Cube Recognition

使用 C++17 与 OpenCV 识别三阶魔方六个面的 54 个色块，将每个面排列为 3×3 颜色矩阵，并生成轮廓标注图、标准化单面图和六面展开图。

![样例六面展开图](docs/images/cube_net.jpg)

项目以传统图像处理为核心：Lab 颜色阈值分割、形态学去噪、轮廓筛选、中心点排序和网格重建。仓库提供 6 张真实样例输入和对应结果，适合展示颜色空间、轮廓分析与可复现实验流程。

## 主要特性

- 使用 OpenCV 8 位 Lab 表示区分 6 类色块颜色。
- 对每个颜色掩膜执行形态学开运算和外轮廓提取。
- 仅在单面恰好获得 9 个候选时生成 3×3 矩阵。
- 校验六类颜色是否各出现 9 次；校验失败时不生成伪完整展开图。
- 默认无界面批处理，输入目录、输出目录均可由命令行指定。
- 使用 CMake 统一 Linux、Visual Studio 和 CI 构建流程。

## 构建

### Ubuntu / Debian

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libopencv-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Windows / Visual Studio 2022

安装“使用 C++ 的桌面开发”、CMake 工具和 OpenCV 后，在仓库根目录运行：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DOpenCV_DIR="C:/path/to/opencv/build" -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

也可以在 Visual Studio 中直接选择“打开本地文件夹”，由内置 CMake 支持加载项目。仓库不提交旧 `.sln/.vcxproj`、用户属性表或 `x64/` 目录，因为这些文件绑定本机 OpenCV 路径或属于编译产物；需要传统解决方案时由 CMake 按当前机器生成。

## 运行

使用仓库自带样例进行无界面处理：

```bash
./build/rubiks_cube_recognition \
  --input examples/input \
  --output output \
  --headless
```

Windows 多配置生成器的可执行文件通常位于 `build/Release/`：

```powershell
.\build\Release\rubiks_cube_recognition.exe `
  --input examples\input `
  --output output `
  --headless
```

追加 `--show` 可逐面显示结果窗口并等待按键。默认使用 `--headless` 语义，适合 CI 和批处理。

## 输入约定

输入目录应包含以下六张图像，文件名同时定义面顺序：

| 文件 | 魔方面 |
| --- | --- |
| `cubeface1.jpg` | Front |
| `cubeface2.jpg` | Back |
| `cubeface3.jpg` | Left |
| `cubeface4.jpg` | Right |
| `cubeface5.jpg` | Up |
| `cubeface6.jpg` | Down |

样例为 1024×1024 图像。固定轮廓面积阈值与当前尺度相关，更换分辨率后需要重新调整。

## 输出

成功运行后，输出目录包含：

```text
processed_<Face>.jpg   # 原图上的色块轮廓和颜色标签
standard_<Face>.jpg    # 标准化 3×3 单面图
comparison_<Face>.jpg  # 检测结果与标准化结果对比
cube_net.jpg           # 六面展开图
```

程序在输入缺失、单面候选数不为 9、颜色总数不满足每类 9 个或图像保存失败时返回非零状态。

## 样例结果

| Front | Right |
| --- | --- |
| ![Front 识别结果](docs/images/comparison_Front.jpg) | ![Right 识别结果](docs/images/comparison_Right.jpg) |

完整六面结果、终端记录、算法选择和阈值表见 [技术报告](docs/technical_report.md)。

## 项目结构

```text
.
├── CMakeLists.txt
├── include/rubiks_cube/core.hpp
├── src/
│   ├── core.cpp
│   └── main.cpp
├── tests/
│   ├── test_core.cpp
│   ├── check_source.py
│   └── check_repository.py
├── examples/input/        # 六张真实样例输入
└── docs/
    ├── technical_report.md
    └── images/            # 已有样例运行证据
```

## 局限与适用边界

- Lab 阈值和 `15000..150000` 像素面积范围针对当前样例，不保证适配其他光照、相机、材质或分辨率。
- 反光、阴影、遮挡、严重透视和复杂背景可能导致漏检或重复分类。
- “每类颜色 9 个”只能发现明显的数量异常，不能证明六面组合一定是物理可解的魔方状态。
- 面朝向和拍摄顺序由输入文件名约定，程序不自动校正旋转方向。
- 当前项目完成色块识别和布局可视化，不包含魔方复原算法。

## 许可

项目源码采用 [MIT License](LICENSE)。OpenCV 的许可边界见 [THIRD_PARTY.md](THIRD_PARTY.md)。样例图像仅用于本项目演示与测试。
