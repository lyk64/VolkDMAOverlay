import argparse
import re
from pathlib import Path

from PIL import Image


def resource_name(name: str) -> str:
    return name.replace(" ", "_")


def check_names(names: list[str]) -> None:
    invalid = [name for name in names if not re.fullmatch(r"[A-Za-z0-9._&'-]+", resource_name(name)) or name.isdigit()]
    if invalid:
        raise SystemExit(f"Names that cannot be embedded as resources: {invalid}")

    seen: dict[str, str] = {}
    for name in names:
        key = resource_name(name).upper()
        if key in seen:
            raise SystemExit(f"{name!r} and {seen[key]!r} map to the same resource name")
        seen[key] = name


def convert(source: Path, size: int, colors: int) -> Image.Image:
    with Image.open(source) as file:
        image = file.convert("RGBA")

    scale = min(1.0, size / max(image.size))
    target = (max(1, round(image.width * scale)), max(1, round(image.height * scale)))
    resized = image.convert("RGBa").resize(target, Image.LANCZOS).convert("RGBA")
    return resized.quantize(colors, method=Image.Quantize.FASTOCTREE) if colors else resized


def write_if_changed(path: Path, text: str) -> None:
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8", newline="\n")


def main() -> None:
    parser = argparse.ArgumentParser(description="Downscale a folder of PNGs and write a resource script that embeds them for volk::overlay::resource_source().")
    parser.add_argument("source", type=Path, help="folder of source PNGs")
    parser.add_argument("output", type=Path, help="folder for the downscaled PNGs; the .rc is written beside it")
    parser.add_argument("--size", type=int, required=True, help="longest side in pixels")
    parser.add_argument("--colors", type=int, default=256, help="palette size, or 0 for full colour")
    args = parser.parse_args()

    sources = sorted(args.source.glob("*.png"))
    if not sources:
        raise SystemExit(f"No PNGs found in {args.source}")

    names = [source.stem for source in sources]
    check_names(names)
    args.output.mkdir(parents=True, exist_ok=True)

    for stale in {p.name for p in args.output.glob("*.png")} - {source.name for source in sources}:
        (args.output / stale).unlink()

    for source in sources:
        convert(source, args.size, args.colors).save(args.output / source.name, optimize=True)

    lines = [f'{resource_name(name)} RCDATA "{args.output.name}/{name}.png"' for name in names]
    write_if_changed(args.output.with_suffix(".rc"), "\n".join(lines) + "\n")

    total = sum(p.stat().st_size for p in args.output.glob("*.png"))
    print(f"{len(names)} textures, {total / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
