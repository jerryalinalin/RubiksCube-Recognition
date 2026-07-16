"""Static checks that remain useful when a local C++ toolchain is unavailable."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    required = [
        ROOT / "CMakeLists.txt",
        ROOT / "include/rubiks_cube/core.hpp",
        ROOT / "src/core.cpp",
        ROOT / "src/main.cpp",
        ROOT / "tests/test_core.cpp",
    ]
    missing = [str(path.relative_to(ROOT)) for path in required if not path.is_file()]
    if missing:
        raise SystemExit(f"missing source files: {missing}")

    source = "\n".join(path.read_text(encoding="utf-8") for path in required)
    forbidden = ["system(\"mkdir", "D:\\Program Files", "C:\\Users\\"]
    hits = [value for value in forbidden if value in source]
    if hits:
        raise SystemExit(f"non-portable source found: {hits}")

    expectations = [
        "row{-1}",
        "col{-1}",
        "--input",
        "--output",
        "--headless",
        "std::filesystem::create_directories",
        "find_package(OpenCV REQUIRED",
        "${OpenCV_INCLUDE_DIRS}",
        "add_test(NAME rubiks_cube_tests",
    ]
    absent = [value for value in expectations if value not in source]
    if absent:
        raise SystemExit(f"source contract missing: {absent}")

    print("source contract: OK")


if __name__ == "__main__":
    main()
