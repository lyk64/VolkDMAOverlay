import argparse
import io
import json
import re
from pathlib import Path

from PIL import Image


def warn(message: str) -> None:
    print(f"embed_textures.py : warning : {message}", flush=True)


def resource_name(name: str) -> str:
    return name.replace(" ", "_")


def embeddable(sources: list[Path]) -> list[Path]:
    kept: list[Path] = []
    seen: dict[str, str] = {}
    for source in sources:
        name = source.stem
        key = resource_name(name).upper()
        if not re.fullmatch(r"[A-Za-z0-9._&'-]+", resource_name(name)) or name.isdigit():
            warn(f"skipped {name!r}: the name cannot be embedded as a resource")
        elif key in seen:
            warn(f"skipped {name!r}: it maps to the same resource name as {seen[key]!r}")
        else:
            seen[key] = name
            kept.append(source)
    return kept


def load_cache(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def encode(source: Path, size: int, colors: int) -> bytes:
    with Image.open(source) as file:
        image = file.convert("RGBA")

    scale = min(1.0, size / max(image.size))
    target = (max(1, round(image.width * scale)), max(1, round(image.height * scale)))
    image = image.convert("RGBa").resize(target, Image.LANCZOS).convert("RGBA")
    if colors:
        image = image.quantize(colors, method=Image.Quantize.FASTOCTREE)

    out = io.BytesIO()
    image.save(out, "PNG", optimize=True)
    return out.getvalue()


def main() -> None:
    parser = argparse.ArgumentParser(description="Downscale a folder of PNGs and write a resource script that embeds them for volk::overlay::resource_source().")
    parser.add_argument("source", type=Path, help="folder of source PNGs")
    parser.add_argument("output", type=Path, help="folder for the downscaled PNGs; the .rc and .cache.json are written beside it")
    parser.add_argument("--size", type=int, required=True, help="longest side in pixels")
    parser.add_argument("--colors", type=int, default=256, help="palette size (default 256), or 0 for full colour")
    parser.add_argument("--force", action="store_true", help="reconvert every PNG even if it looks up to date")
    args = parser.parse_args()

    sources = embeddable(sorted(args.source.glob("*.png")))
    if not sources:
        raise SystemExit(f"No embeddable PNGs in {args.source}")

    rc_path = args.output.parent / f"{args.output.name}.rc"
    cache_path = args.output.parent / f"{args.output.name}.cache.json"
    settings = {"size": args.size, "colors": args.colors}
    cache = load_cache(cache_path)
    seen = {} if args.force or cache.get("settings") != settings else cache.get("sources", {})
    args.output.mkdir(parents=True, exist_ok=True)

    for stale in {p.name for p in args.output.glob("*.png")} - {source.name for source in sources}:
        (args.output / stale).unlink()

    signatures: dict[str, list[int]] = {}
    updated = 0
    for source in sources:
        target = args.output / source.name
        stat = source.stat()
        signature = [stat.st_size, stat.st_mtime_ns]
        if target.exists() and seen.get(source.name) == signature:
            signatures[source.name] = signature
            continue

        try:
            data = encode(source, args.size, args.colors)
        except OSError as error:
            warn(f"skipped {source.name}: {error}")
            continue

        if not target.exists() or target.read_bytes() != data:
            target.write_bytes(data)
            updated += 1
        signatures[source.name] = signature

    embedded = [source.stem for source in sources if (args.output / source.name).exists()]
    lines = [f'{resource_name(name)} RCDATA "{args.output.name}/{name}.png"' for name in embedded]
    text = "\n".join(lines) + "\n"
    if not rc_path.exists() or rc_path.read_text(encoding="utf-8") != text:
        rc_path.write_text(text, encoding="utf-8", newline="\n")

    cache_text = json.dumps({"settings": settings, "sources": signatures}, indent=1)
    if not cache_path.exists() or cache_path.read_text(encoding="utf-8") != cache_text:
        cache_path.write_text(cache_text, encoding="utf-8")

    print(f"{len(embedded)} textures embedded, {updated} updated")


if __name__ == "__main__":
    main()
