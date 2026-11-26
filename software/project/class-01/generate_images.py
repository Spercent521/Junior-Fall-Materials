from pathlib import Path


def write_svg(path: Path, background: str, label: str):
    path.write_text(
        f"""<svg xmlns="http://www.w3.org/2000/svg" width="900" height="520" viewBox="0 0 900 520">
<rect width="900" height="520" fill="{background}"/>
<circle cx="450" cy="235" r="135" fill="white" opacity=".22"/>
<path d="M270 330 L630 330" stroke="white" stroke-width="5" opacity=".8"/>
<text x="450" y="240" text-anchor="middle" font-family="Arial" font-size="46" fill="white">{label}</text>
<text x="450" y="385" text-anchor="middle" font-family="Arial" font-size="22" fill="white" opacity=".85">Random Image Service</text>
</svg>""",
        encoding="utf-8",
    )


def main():
    output = Path("images")
    output.mkdir(exist_ok=True)
    write_svg(output / "sample-blue.svg", "#2563eb", "IMAGE 01")
    write_svg(output / "sample-teal.svg", "#0f766e", "IMAGE 02")
    write_svg(output / "sample-purple.svg", "#7c3aed", "IMAGE 03")
    print(f"已生成测试图片：{output.resolve()}")


if __name__ == "__main__":
    main()
