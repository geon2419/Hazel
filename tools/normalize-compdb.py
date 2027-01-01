"""Create a first-party clang-tidy database without changing Premake's output."""

import json
import os
from pathlib import Path
import sys


def normalize(arguments, sdk):
    result = [arguments[0], "-isysroot", str(sdk)]
    for arg in arguments[1:]:
        if arg == "-arch arm64":
            result.extend(["-arch", "arm64"])
        elif arg.endswith(" (framework directory)") and result[-1] == "-isystem":
            result[-1] = "-iframework"
            result.append(arg[:-len(" (framework directory)")])
        else:
            result.append(arg)
    return result


def main():
    source, destination = map(Path, sys.argv[1:3])
    sdk = Path(sys.argv[3]) if sys.argv[3] else None
    if sdk and (not sdk.is_dir() or not sdk.is_absolute()):
        raise SystemExit(f"Invalid macOS SDK: {sdk}")
    required = {"-std=c++23", "-DHZ_DEBUG", "-DGLFW_INCLUDE_NONE", "-DHZ_ENABLE_ASSERTS", "-Werror"}
    required.update({"-DHZ_PLATFORM_MACOS", "-DGL_SILENCE_DEPRECATION"} if sdk else {"-DHZ_PLATFORM_LINUX"})
    root = Path(__file__).resolve().parents[1]
    expected = set()
    for project in ("Hazel", "Hazel-Test", "Sandbox"):
        files = set((root / project / "src").rglob("*.cpp"))
        if not files:
            raise SystemExit(f"No C++ sources in {project}/src")
        expected.update(files)
    selected = {}
    for entry in json.loads(source.read_text(encoding="utf-8")):
        path = (Path(entry["directory"]) / entry["file"]).resolve()
        if path not in expected:
            continue
        args = normalize(entry["arguments"], sdk) if sdk else entry["arguments"]
        if path in selected:
            raise SystemExit(f"Ambiguous compile commands for {path}")
        if not required.issubset(args):
            raise SystemExit(f"Missing Debug C++23 target flags for {path}")
        entry["arguments"] = args
        selected[path] = entry

    missing = expected.difference(selected)
    if not selected or missing:
        raise SystemExit(f"Incomplete compilation database. Missing: {sorted(map(str, missing))}")
    destination.mkdir(parents=True, exist_ok=True)
    (destination / "compile_commands.json").write_text(json.dumps(list(selected.values())), encoding="utf-8")
    print(f"clang-tidy: {len(selected)} first-party translation units", file=sys.stderr)
    for path in sorted(selected):
        sys.stdout.buffer.write(os.fsencode(path.relative_to(root)) + b"\0")


if __name__ == "__main__":
    main()
