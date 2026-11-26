"""Regenerate logs, numerical tables and figures from the actual solver."""
from datetime import datetime
import importlib.metadata
import json
from pathlib import Path
import platform
import subprocess
import sys
import tempfile
from zoneinfo import ZoneInfo
import zipfile

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import networkx as nx
import numpy as np
from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"src"))
from solve import run


def capture(command, output):
    completed = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    stamp = datetime.now(ZoneInfo("Asia/Shanghai")).isoformat(timespec="seconds")
    shown = list(command)
    try:
        shown[0] = str(Path(shown[0]).relative_to(ROOT))
    except ValueError:
        shown[0] = Path(shown[0]).name
    text = (f"Run time (Asia/Shanghai): {stamp}\n"
            f"$ {' '.join(shown)}\n" + completed.stdout + completed.stderr
            + f"\nExit status: {completed.returncode}\n")
    output.write_text(text)
    print(text, end="")
    completed.check_returncode()


def main():
    for directory in ("results/logs", "results/figures", "results/screenshots",
                      "docs/latex/assets", "docs/latex/generated", "submission"):
        (ROOT/directory).mkdir(parents=True, exist_ok=True)
    # Commands in logs are portable; executable selection uses the active venv.
    for part in ("1", "2", "3"):
        capture([sys.executable, "src/solve.py", "--part", part],
                ROOT/f"results/logs/problem{part}_run.txt")
    capture([sys.executable, "src/verify.py"], ROOT/"results/logs/verification.txt")
    environment = {"python": platform.python_version(),
                   **{name: importlib.metadata.version(name) for name in
                      ("numpy", "scipy", "networkx", "matplotlib")}}
    (ROOT/"results/logs/environment.json").write_text(
        json.dumps(environment, indent=2)+"\n")
    results = run()
    rows = []
    for r in results["sensitivity"]:
        label = {"a": "$a$", "b": "$b$", "fixed": "$F$"}[r["parameter"]]
        sign = f"{100*r['change']:+.0f}\\%"
        x, y = r["integer"]
        rows.append(f"{label} & {sign} & {r['value']:.2f} & {x} & {y} & "
                    f"{r['integer_profit']:.3f} \\\\")
    (ROOT/"docs/latex/generated/sensitivity.tex").write_text("\n".join(rows)+"\n")
    rows = []
    for r in results["sensitivity"][1::2]:
        label = {"a": "$a$", "b": "$b$", "fixed": "$F$"}[r["parameter"]]
        dx, dy = r["local_derivative_x"]
        ex, ey = r["elasticity_x"]
        rows.append(f"{label} & {dx:.4f} & {dy:.4f} & "
                    f"{ex:.4f} & {ey:.4f} & {r['elasticity_profit']:.4f} \\\\")
    (ROOT/"docs/latex/generated/derivatives.tex").write_text("\n".join(rows)+"\n")
    env_text = ", ".join(f"{k} {v}" for k, v in environment.items())
    (ROOT/"docs/latex/generated/environment.tex").write_text(
        env_text.replace("_", r"\_")+"\n")
    fig, ax = plt.subplots(figsize=(8, 3.8), layout="constrained")
    base = results["problem1"]["integer_profit"]
    for i, name in enumerate(("a", "b", "fixed")):
        selected = [r for r in results["sensitivity"] if r["parameter"] == name]
        ax.bar(np.array([0, 1])+i*0.24-0.24,
               [(r["integer_profit"]/base-1)*100 for r in selected],
               width=0.23, label=name, color=["#287c8e", "#c85955", "#687b43"][i])
    ax.set_xticks([0, 1], ["Parameter -10%", "Parameter +10%"])
    ax.set_ylabel("Optimal integer profit change (%)")
    ax.axhline(0, color="black", linewidth=0.7)
    ax.legend()
    fig.savefig(ROOT/"results/figures/sensitivity.png", dpi=200)
    plt.close(fig)
    p = json.loads((ROOT/"results/data/inputs.json").read_text())["problem3"]
    graph = nx.DiGraph()
    graph.add_weighted_edges_from(p["edges"])
    positions = {1: (0, 1), 2: (1, 2), 3: (1, 1), 4: (1, 0),
                 5: (2, 2), 6: (2, 0), 7: (3.2, 0),
                 8: (4, 1), 9: (3.2, 2)}
    fig, ax = plt.subplots(figsize=(9, 4.7), layout="constrained")
    route = results["problem3"]["route"]
    optimal = set(zip(route, route[1:]))
    nx.draw_networkx_nodes(graph, positions, node_color="white",
                           edgecolors="#353535", node_size=850, ax=ax)
    nx.draw_networkx_labels(graph, positions,
                            labels={n: f"v{n}" for n in graph}, ax=ax)
    for u, v in graph.edges:
        curvature = 0.10 if {u, v} == {5, 6} else 0
        nx.draw_networkx_edges(
            graph, positions, edgelist=[(u, v)], node_size=850,
            arrowsize=17, width=2 if (u, v) in optimal else 1,
            edge_color="#bc3f49" if (u, v) in optimal else "#777777",
            connectionstyle=f"arc3,rad={curvature}", ax=ax)
        nx.draw_networkx_edge_labels(
            graph, positions, edge_labels={(u, v): graph[u][v]["weight"]},
            connectionstyle=f"arc3,rad={curvature}", font_size=10, ax=ax)
    ax.set_axis_off()
    fig.savefig(ROOT/"results/figures/shortest_path.png", dpi=200)
    plt.close(fig)
    # Preserve extracted originals on routine runs.
    with zipfile.ZipFile(ROOT/"docs/assginment/第三次上机题目.docx") as archive:
        with tempfile.TemporaryDirectory() as temporary:
            for name, target in (("image1.wmf", "original_objective.png"),
                                 ("image2.wmf", "original_constraints.png")):
                if (ROOT/"docs/latex/assets"/target).is_file():
                    continue
                source = Path(temporary)/name
                source.write_bytes(archive.read("word/media/"+name))
                subprocess.run(
                    ["inkscape", str(source), "--export-type=png",
                     "--export-dpi=240",
                     f"--export-filename={ROOT/'docs/latex/assets'/target}"],
                    check=True, capture_output=True)
    target = ROOT/"docs/latex/assets/original_graph.png"
    if not target.is_file():
        # The local EMF importer crashes; LibreOffice renders this original
        # Visio preview correctly. Its second page contains only the diagram.
        with tempfile.TemporaryDirectory() as temporary:
            subprocess.run(
                ["soffice", f"-env:UserInstallation=file://{temporary}/profile",
                 "--headless", "--convert-to", "pdf", "--outdir", temporary,
                 str(ROOT/"docs/assginment/第三次上机题目.docx")],
                check=True, capture_output=True)
            pdf = Path(temporary)/"第三次上机题目.pdf"
            prefix = Path(temporary)/"diagram"
            subprocess.run(["pdftoppm", "-f", "2", "-l", "2", "-singlefile",
                            "-r", "220", "-png", str(pdf), str(prefix)],
                           check=True, capture_output=True)
            image = Image.open(str(prefix)+".png").convert("RGB")
            bounds = ImageChops.difference(
                image, Image.new("RGB", image.size, "white")).getbbox()
            if bounds is None:
                raise ValueError("Empty original diagram.")
            image.crop(bounds).save(target)


if __name__ == "__main__":
    main()
