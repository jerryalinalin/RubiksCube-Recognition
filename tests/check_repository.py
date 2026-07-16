"""Repository, privacy, evidence, and Markdown-link contract checks."""

import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def fail(message: str) -> None:
    raise SystemExit(message)


def check_required_files() -> None:
    required = (
        "README.md",
        "LICENSE",
        "THIRD_PARTY.md",
        "CMakeLists.txt",
        ".gitignore",
        ".gitattributes",
        ".github/workflows/ci.yml",
        "docs/technical_report.md",
        "docs/images/terminal_processing.jpg",
        "docs/images/cube_net.jpg",
    )
    missing = [path for path in required if not (ROOT / path).is_file()]
    if missing:
        fail(f"missing required files: {missing}")


def check_evidence() -> None:
    inputs = sorted((ROOT / "examples/input").glob("cubeface*.jpg"))
    comparisons = sorted((ROOT / "docs/images").glob("comparison_*.jpg"))
    if len(inputs) != 6 or len(comparisons) != 6:
        fail(f"unexpected evidence count: inputs={len(inputs)}, comparisons={len(comparisons)}")


def check_repository_hygiene() -> None:
    forbidden_suffixes = {".exe", ".dll", ".lib", ".obj", ".pdb", ".ilk", ".idb", ".tlog", ".user"}
    offenders = [path.relative_to(ROOT) for path in ROOT.rglob("*") if path.is_file() and path.suffix.lower() in forbidden_suffixes]
    if offenders:
        fail(f"build artifacts found: {offenders}")
    if list(ROOT.rglob("*.pdf")):
        fail("PDF files must be converted to repository-native documentation")


def check_privacy() -> None:
    identifiers = (
        ("林" + "佳钰").encode(),
        ("233" + "5052103").encode(),
        ("上海" + "理工").encode(),
        ("jerry" + "alinalin").encode(),
        ("ai" + "jer").encode(),
        b"C:\\Users\\",
        ("D:\\" + "桌面").encode(),
    )
    offenders = []
    for path in ROOT.rglob("*"):
        if not path.is_file() or ".git" in path.parts:
            continue
        content = path.read_bytes()
        if any(identifier.lower() in content.lower() for identifier in identifiers):
            offenders.append(path.relative_to(ROOT))
    if offenders:
        fail(f"privacy identifiers found: {offenders}")


def check_markdown_links() -> None:
    link_pattern = re.compile(r"\[[^]]*\]\(([^)]+)\)")
    broken = []
    for markdown in ROOT.rglob("*.md"):
        for target in link_pattern.findall(markdown.read_text(encoding="utf-8")):
            if target.startswith(("http://", "https://", "#", "mailto:")):
                continue
            path_part = target.split("#", 1)[0]
            if path_part and not (markdown.parent / path_part).resolve().exists():
                broken.append(f"{markdown.relative_to(ROOT)} -> {target}")
    if broken:
        fail("broken Markdown links:\n" + "\n".join(broken))


def main() -> None:
    check_required_files()
    check_evidence()
    check_repository_hygiene()
    check_privacy()
    check_markdown_links()
    print("repository contract: OK")


if __name__ == "__main__":
    main()
