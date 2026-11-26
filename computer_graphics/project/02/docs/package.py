#!/usr/bin/env python3
"""Package source materials and verify a fresh extraction using standard-library tools."""
import datetime
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
NAME = "191242-20241003223-\u5b59\u6cfd\u9f99"
ARCHIVE = ROOT / "submission" / (NAME + ".zip")
TOP = "computer-graphics-02"


def files_to_ship():
    files = [ROOT / name for name in ("README.md", ".gitignore", "Makefile")]
    for base in ("src", "docs"):
        for path in sorted((ROOT / base).rglob("*")):
            rel = path.relative_to(ROOT)
            excluded = {"build", "__pycache__", "secrets", "private", "node_modules", "venv"}
            if not path.is_file() or path.is_symlink():
                continue
            if any(part in excluded or part.startswith(".") for part in rel.parts):
                continue
            if path.name.startswith(".") or path.suffix in {".pyc", ".aux", ".toc", ".out"}:
                continue
            if ".local." in path.name or path.name.endswith(".local"):
                continue
            # Source and evidence are explicit types, never arbitrary local credentials.
            if path.name == "Makefile" or path.suffix in {
                ".cpp", ".hpp", ".mk", ".md", ".py", ".tex", ".pdf", ".png", ".txt", ".docx"
            }:
                files.append(path)
    return sorted(files)


def package():
    report = ROOT / "docs/report/report.pdf"
    if not report.is_file():
        raise RuntimeError("Run make report first")
    ARCHIVE.parent.mkdir(exist_ok=True)
    shutil.copy2(report, ARCHIVE.parent / (NAME + ".pdf"))
    manifest = []
    with zipfile.ZipFile(ARCHIVE, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in files_to_ship():
            rel = path.relative_to(ROOT).as_posix()
            manifest.append(hashlib.sha256(path.read_bytes()).hexdigest() + "  " + rel)
            archive.write(path, TOP + "/" + rel)
        archive.writestr(TOP + "/MANIFEST.sha256", "\n".join(manifest) + "\n")
    print("Created", ARCHIVE.relative_to(ROOT))
    print("Manifest files:", len(manifest))


def verify():
    log_path = ROOT / "docs/results/package-validation.txt"
    with log_path.open("w", encoding="utf-8") as log, tempfile.TemporaryDirectory(
        prefix="cg02-reproduction-"
    ) as temp:
        def note(message):
            print(message, flush=True)
            log.write(message + "\n")
            log.flush()

        now = datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8)))
        note("Verification time (Asia/Shanghai): " + now.isoformat())
        with zipfile.ZipFile(ARCHIVE) as archive:
            bad = archive.testzip()
            if bad:
                raise RuntimeError("ZIP CRC failed: " + bad)
            for name in archive.namelist():
                p = pathlib.PurePosixPath(name)
                if p.is_absolute() or ".." in p.parts or p.parts[0] != TOP:
                    raise RuntimeError("Unsafe archive path: " + name)
            archive.extractall(temp)
        extracted = pathlib.Path(temp) / TOP
        manifest = (extracted / "MANIFEST.sha256").read_text(encoding="utf-8").splitlines()
        for line in manifest:
            digest, rel = line.split("  ", 1)
            if hashlib.sha256((extracted / rel).read_bytes()).hexdigest() != digest:
                raise RuntimeError("SHA-256 failed: " + rel)
        note("PASS ZIP CRC and SHA-256 manifest: " + str(len(manifest)) + " files")
        for command in (["make", "-j4"], ["make", "check"], ["make", "-B", "report"]):
            note("$ " + " ".join(command))
            result = subprocess.run(
                command, cwd=extracted, stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT, text=True, errors="replace", timeout=240,
            )
            log.write(result.stdout)
            log.flush()
            if result.returncode:
                raise RuntimeError("Fresh extraction command failed; inspect " + str(log_path))
            note("PASS exit=0")
        texlog = (extracted / "build/report/report.log").read_text(errors="replace")
        failures = ("Overfull \\hbox", "Overfull \\vbox", "There were undefined references",
                    "Missing character:", "LaTeX Warning: Label(s) may have changed",
                    "Rerun to get outlines right")
        for text in failures:
            if text in texlog:
                raise RuntimeError("Report diagnostic: " + text)
        note("PASS regenerated report: no overflow, missing glyphs, stale labels, or undefined references")
        note("Window UI tests were NOT rerun from extracted copy; original live-window evidence is separate.")
        note("PASS fresh-source reproduction")


if __name__ == "__main__":
    try:
        if sys.argv[1:] == ["--verify"]:
            verify()
        elif not sys.argv[1:]:
            package()
        else:
            raise RuntimeError("Usage: package.py [--verify]")
    except Exception as error:
        print("FAIL:", error, file=sys.stderr)
        sys.exit(1)
