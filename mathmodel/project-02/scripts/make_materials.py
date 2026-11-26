from __future__ import annotations

from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from solve_problem1 import THICKNESS, solve as solve1
from solve_problem2 import solve as solve2
from solve_problem3 import solve as solve3


OUT = ROOT / "results" / "figures"
OUT.mkdir(parents=True, exist_ok=True)


def font(size: int, bold: bool = False):
    candidates = [
        "/System/Library/Fonts/PingFang.ttc",
        "/System/Library/Fonts/STHeiti Light.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    ]
    for path in candidates:
        if Path(path).exists():
            try:
                return ImageFont.truetype(path, size=size, index=1 if bold else 0)
            except Exception:
                return ImageFont.truetype(path, size=size)
    return ImageFont.load_default()


def save_problem1(result, global_limit: bool = False) -> None:
    image = Image.new("RGB", (1200, 720), "white")
    draw = ImageDraw.Draw(image)
    title = font(34, True)
    body = font(24)
    small = font(20)
    draw.text((50, 35), "问题一运行结果：两辆平板车装货方案", fill="#111111", font=title)
    draw.text((50, 95), f"最大总装载厚度：{result.total_thickness / 10:.1f} cm    剩余空间：{(20400-result.total_thickness)/10:.1f} cm", fill="#222222", font=body)
    labels = [f"C{i}" for i in range(1, 8)]
    for row, (name, counts, thickness, weight, special) in enumerate(
        [
            ("平板车 A", result.truck_a, result.truck_a_thickness, result.truck_a_weight, result.truck_a_special),
            ("平板车 B", result.truck_b, result.truck_b_thickness, result.truck_b_weight, result.truck_b_special),
        ]
    ):
        y = 180 + row * 220
        draw.text((50, y), name, fill="#111111", font=body)
        draw.text((220, y), f"厚度 {thickness / 10:.1f}/1020.0 cm", fill="#333333", font=small)
        draw.text((540, y), f"重量 {weight / 1000:.1f}/40.0 t", fill="#333333", font=small)
        draw.text((790, y), f"C5-C7 {special / 10:.1f}/302.7 cm", fill="#333333", font=small)
        x0, y0, width, height = 220, y + 60, 850, 58
        draw.rectangle((x0, y0, x0 + width, y0 + height), outline="#555555", width=2)
        cursor = x0
        colors = ["#4e79a7", "#59a14f", "#f28e2b", "#e15759", "#b07aa1", "#76b7b2", "#edc949"]
        for label, count, color, t in zip(labels, counts, colors, THICKNESS):
            segment = width * count * t / 10200
            draw.rectangle((cursor, y0, cursor + segment, y0 + height), fill=color, outline="white")
            if segment > 35:
                text = f"{label}:{count}"
                segment_font = small
                for size in range(20, 9, -1):
                    segment_font = font(size)
                    if draw.textlength(text, font=segment_font) <= segment - 8:
                        break
                draw.text((cursor + 4, y0 + 13), text, fill="white", font=segment_font)
            cursor += segment
    note = "条形图按实际厚度比例显示；302.7 cm 限制按每辆车分别计算。"
    if global_limit:
        note = f"两车合计 C5-C7 厚度 {(result.truck_a_special+result.truck_b_special)/10:.1f}/302.7 cm；条形图按厚度比例显示。"
    draw.text((50, 665), note, fill="#555555", font=small)
    image.save(OUT / ("problem1_global_result.png" if global_limit else "problem1_result.png"))


def save_problem2(result) -> None:
    image = Image.new("RGB", (1400, 900), "white")
    draw = ImageDraw.Draw(image)
    title = font(34, True)
    body = font(22)
    small = font(18)
    draw.text((45, 30), "问题二运行结果：车间比赛安排", fill="#111111", font=title)
    draw.text((45, 85), f"最大车间总得分：{result['max_score']}    全能队员：{result['all_round_players']}", fill="#222222", font=body)
    left, top = 45, 145
    cell_w, cell_h = 82, 42
    draw.text((left, top - 38), "队员", fill="#222222", font=small)
    for e in range(1, 6):
        draw.text((left + e * cell_w + 22, top - 38), f"单项{e}", fill="#222222", font=small)
    for p in range(1, 15):
        y = top + p * cell_h
        draw.text((left + 5, y + 10), str(p), fill="#222222", font=small)
        if p in result["all_round_players"]:
            for e in range(1, 6):
                draw.rectangle((left + e * cell_w, y, left + (e + 1) * cell_w, y + cell_h), fill="#4e79a7", outline="white")
                draw.text((left + e * cell_w + 26, y + 10), "全能", fill="white", font=small)
        else:
            events = set(result["single_players"][p])
            for e in range(1, 6):
                color = "#59a14f" if e in events else "#eeeeee"
                draw.rectangle((left + e * cell_w, y, left + (e + 1) * cell_w, y + cell_h), fill=color, outline="white")
                if e in events:
                    draw.text((left + e * cell_w + 30, y + 10), "√", fill="white", font=small)
    y = top + 15 * cell_h + 20
    draw.text((left, y), f"各单项参赛人数：{result['event_counts']}；全能贡献：{result['all_round_score']}；单项贡献：{result['single_score']}", fill="#333333", font=body)
    draw.text((left, y + 45), "蓝色表示全能队员，绿色表示单项参赛，灰色表示未参加该单项。", fill="#555555", font=small)
    image.save(OUT / "problem2_result.png")


def save_problem3(route: list[int], length: int) -> None:
    image = Image.new("RGB", (1200, 760), "white")
    draw = ImageDraw.Draw(image)
    title = font(34, True)
    body = font(24)
    draw.text((45, 30), "问题三运行结果：TSP 最短路线", fill="#111111", font=title)
    draw.text((45, 85), f"最短闭合路线长度：{length}    路线：{' → '.join(map(str, route))}", fill="#222222", font=body)
    import math
    from solve_problem3 import DIST
    points = {
        city: (600 + 400 * math.cos(-math.pi/2 + k*2*math.pi/10),
               400 + 230 * math.sin(-math.pi/2 + k*2*math.pi/10))
        for k, city in enumerate(route[:-1])
    }
    for a, b in zip(route, route[1:]):
        draw.line((*points[a], *points[b]), fill="#4e79a7", width=5)
        x, y = ((points[a][0] + points[b][0])/2, (points[a][1] + points[b][1])/2)
        draw.text((x, y), str(DIST[a-1, b-1]), fill="#222222", font=font(18))
    city_font = font(18, True)
    for city, (x, y) in points.items():
        draw.ellipse((x - 22, y - 22, x + 22, y + 22), fill="#f28e2b", outline="#333333", width=2)
        draw.text((x - 8, y - 12), str(city), fill="white", font=city_font)
    draw.text((45, 690), "示意图按路线顺序排列城市；边上的数字为题给距离，位置不代表真实坐标。", fill="#555555", font=font(20))
    image.save(OUT / "problem3_result.png")


def main() -> None:
    r1 = solve1()
    r2 = solve2()
    length, route = solve3()
    save_problem1(r1)
    save_problem2(r2)
    save_problem3(route, length)
    from check_global_limit import solve as solve_global
    save_problem1(solve_global(), global_limit=True)
    print(f"Saved result images to {OUT}")


if __name__ == "__main__":
    main()
