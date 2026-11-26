"""Package current sources and the final PDF without local environments or caches."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


ROOT = Path(__file__).resolve().parents[1]
REPORT_NAME = "\u6570\u5b66\u5efa\u6a21\u7b2c\u4e8c\u6b21\u4e0a\u673a\u62a5\u544a_\u5b59\u6cfd\u9f99.pdf"
REPORT = ROOT / "submission" / REPORT_NAME
OUTPUT = ROOT / "submission" / "project-02_\u63d0\u4ea4\u6750\u6599.zip"
IGNORED = {
    "__pycache__", ".venv", "venv", "env", ".git", ".idea", "node_modules",
    ".pytest_cache", ".mypy_cache", ".ruff_cache", ".ipynb_checkpoints",
    "htmlcov",
}
CACHE_SUFFIXES = {
    ".pyc", ".pyo", ".aux", ".log", ".out", ".toc", ".xdv", ".fls",
    ".fdb_latexmk", ".bbl", ".blg", ".bcf", ".loa", ".lof", ".lot",
    ".lol", ".tmp", ".swp", ".swo",
}


def submission_files():
    for path in sorted(ROOT.rglob("*")):
        relative = path.relative_to(ROOT)
        if not path.is_file() or any(part in IGNORED for part in relative.parts):
            continue
        if relative.parts[0] in {"build", "dist", "tmp", ".cache"}:
            continue
        if relative.parts[0] == "submission":
            continue
        if path.name in {".DS_Store", "Thumbs.db", "Desktop.ini", ".coverage"}:
            continue
        if path.name.startswith(".env") and path.name != ".env.example":
            continue
        if path.name.startswith(("._", "~$", ".~lock.")):
            continue
        if path.name.endswith(("~", ".synctex.gz", ".synctex(busy)", ".run.xml")):
            continue
        if path.suffix in CACHE_SUFFIXES:
            continue
        yield path
    yield REPORT


def main():
    if not REPORT.is_file():
        raise FileNotFoundError(f"Build the report before packaging: {REPORT}")
    temporary = OUTPUT.with_suffix(".zip.tmp")
    try:
        with ZipFile(temporary, "w", ZIP_DEFLATED) as archive:
            for path in submission_files():
                archive.write(path, Path(ROOT.name) / path.relative_to(ROOT))
        temporary.replace(OUTPUT)
    finally:
        temporary.unlink(missing_ok=True)
    print(OUTPUT)


if __name__ == "__main__":
    main()
