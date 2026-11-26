"""Rebuild the report from Markdown with temporary LaTeX compilation files."""

import json
from pathlib import Path
import shutil
import subprocess
import tempfile

import pypandoc


ROOT = Path(__file__).resolve().parents[1]
REPORT = ROOT / "report"
SOURCE = REPORT / "实验二 UI页面设计说明.md"


def main():
    ast = json.loads(pypandoc.convert_file(str(SOURCE), "json"))
    blocks = []
    subsection_seen = False
    for block in ast["blocks"]:
        if block["t"] == "Header":
            level, attributes, inlines = block["c"]
            title = "".join(
                inline.get("c", "") for inline in inlines if inline["t"] == "Str"
            )
            if level == 1:
                subsection_seen = False
            if (level == 1 and title in ("主页面", "表单与弹窗", "核对记录", "HTML流程补充验证")) or (
                level == 2 and subsection_seen
            ):
                blocks.append({"t": "RawBlock", "c": ["latex", r"\clearpage"]})
            if level == 2:
                subsection_seen = True
        if block["t"] == "Table":
            for column, width in zip(block["c"][2], (0.24, 0.76)):
                column[1] = {"t": "ColWidth", "c": width}
        blocks.append(block)
    ast["blocks"] = blocks
    pypandoc.convert_text(
        json.dumps(ast, ensure_ascii=False),
        "latex",
        format="json",
        outputfile=str(REPORT / "body.tex"),
        extra_args=["--number-sections"],
    )
    compiler = shutil.which("xelatex")
    if not compiler:
        raise SystemExit("XeLaTeX is required to rebuild the PDF.")
    with tempfile.TemporaryDirectory(prefix="class02-report-") as temporary:
        command = [
            compiler,
            "-interaction=nonstopmode",
            "-halt-on-error",
            f"-output-directory={temporary}",
            "report.tex",
        ]
        for _ in range(2):
            result = subprocess.run(
                command, cwd=REPORT, text=True, capture_output=True
            )
            if result.returncode:
                raise SystemExit(result.stdout[-8000:] + result.stderr)
        warnings = [
            line for line in result.stdout.splitlines()
            if any(word in line for word in ("Overfull", "Missing character", "Warning"))
        ]
        if warnings:
            print("\n".join(warnings))
        shutil.copy2(Path(temporary) / "report.pdf", REPORT / "report.pdf")
    print(REPORT / "report.pdf")


if __name__ == "__main__":
    main()
