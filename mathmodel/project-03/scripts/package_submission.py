"""Whitelist packaging and extraction-based integrity checks."""
from pathlib import Path
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    pdf = ROOT/"submission/数学建模第三次上机报告_孙泽龙_20241003223.pdf"
    if not pdf.is_file():
        raise SystemExit("Build the report first.")
    names = [
        "README.md", "requirements.txt", ".gitignore",
        "src/solve.py", "src/verify.py",
        "docs/assginment/第三次上机题目.docx", "docs/solution_notes.md",
        "docs/latex/main.tex", "docs/latex/assets/cug-emblem.png",
        "docs/latex/assets/original_graph.png",
        "docs/latex/assets/original_objective.png",
        "docs/latex/assets/original_constraints.png",
        "docs/latex/generated/sensitivity.tex",
        "docs/latex/generated/derivatives.tex",
        "docs/latex/generated/environment.tex",
        "results/data/inputs.json", "results/data/solutions.json",
        "results/logs/problem1_run.txt", "results/logs/problem2_run.txt",
        "results/logs/problem3_run.txt", "results/logs/verification.txt",
        "results/logs/environment.json", "results/screenshots/README.md",
        "results/figures/sensitivity.png", "results/figures/shortest_path.png",
        "scripts/make_materials.py", "scripts/build_report.sh",
        "scripts/package_submission.py", "scripts/submit.sh",
    ]
    paths = [ROOT/name for name in names] + [pdf]
    for part in (1, 2, 3):
        screenshot = ROOT/f"results/screenshots/problem{part}_terminal.png"
        if screenshot.is_file():
            paths.append(screenshot)
    for path in paths:
        if not path.is_file():
            raise FileNotFoundError(path.relative_to(ROOT))
    paths = sorted(set(paths))
    output = ROOT/"submission/project-03_提交材料.zip"
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in paths:
            archive.write(path, Path("project-03")/path.relative_to(ROOT))
    with zipfile.ZipFile(output) as archive:
        if archive.testzip() is not None:
            raise AssertionError("ZIP checksum failure.")
        with tempfile.TemporaryDirectory() as temporary:
            archive.extractall(temporary)
            extracted = Path(temporary)/"project-03"
            for path in paths:
                relative = path.relative_to(ROOT)
                if (extracted/relative).read_bytes() != path.read_bytes():
                    raise AssertionError(f"Content mismatch: {relative}")
            for required in ("src/solve.py", "src/verify.py",
                             "results/data/inputs.json", "docs/latex/main.tex",
                             "docs/latex/generated/sensitivity.tex",
                             "docs/latex/assets/cug-emblem.png"):
                if not (extracted/required).is_file():
                    raise AssertionError(f"Missing dependency: {required}")
    print(f"Archive: {output.relative_to(ROOT)}")
    print(f"Verified: {len(paths)} files; checksum and extracted contents PASS")


if __name__ == "__main__":
    main()
