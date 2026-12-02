#!/usr/bin/env python3
"""Build a Rainmeter .rmskin package from the checked-out skin."""
import argparse
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def skin_version():
    text = (ROOT / "Weather/Weather.ini").read_text(encoding="utf-16")
    match = re.search(r"(?im)^\s*Version\s*=\s*(\S+)\s*$", text)
    if not match:
        raise ValueError("Weather/Weather.ini has no Version= value")
    return match.group(1)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", help="package version (must match Weather.ini)")
    args = parser.parse_args()
    try:
        weather_version = skin_version()
        version = args.version or weather_version
        if version != weather_version:
            raise ValueError(f"version {version!r} does not match Weather.ini ({weather_version!r})")
        if not re.fullmatch(r"\d+\.\d+\.\d+", version):
            raise ValueError(f"invalid version: {version!r}")
        files = sorted(path for dirname in ("Weather", "@Resources")
                       for path in (ROOT / dirname).rglob("*") if path.is_file())
        if not files:
            raise ValueError("no skin files found")
        output = ROOT / "dist" / f"illustro-pro-weather_{version}.rmskin"
        output.parent.mkdir(parents=True, exist_ok=True)
        ini = "\r\n".join((
            "[rmskin]", "Name=illustro-pro-weather", "Author=Kucharskov",
            f"Version={version}", "MinimumRainmeter=4.5.0", "MinimumWindows=5.1",
            "LoadType=Skin", r"Load=illustro-pro-weather\Weather\Weather.ini",
            r"VariableFiles=illustro-pro-weather\@Resources\Settings.inc", "",
        )).encode("utf-8")
        with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            archive.writestr("RMSKIN.ini", ini)
            for path in files:
                relative = path.relative_to(ROOT).as_posix()
                archive.write(path, f"Skins/illustro-pro-weather/{relative}")
        zip_size = output.stat().st_size
        with output.open("ab") as package:
            package.write(zip_size.to_bytes(8, "little"))
            package.write(b"\x00RMSKIN\x00")
        print(output)
    except (OSError, ValueError, zipfile.BadZipFile) as error:
        print(f"make-rmskin: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
