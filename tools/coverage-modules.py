"""Aggregate LLVM's per-file counts, not the unweighted average of file percentages."""

import json
import sys
from collections import Counter, defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1] / "Hazel" / "src"


def read_counts(path):
    data = json.loads(path.read_text(encoding="utf-8"))["data"][0]
    modules = defaultdict(Counter)
    for item in data["files"]:
        source = Path(item["filename"]).resolve().relative_to(ROOT)
        module = source.parts[1] if len(source.parts) >= 3 else "Other"
        if source.parts[:2] == ("Hazel", "Core") and source.stem == "Application":
            module = "Application"
        for metric in ("lines", "branches"):
            counts = item["summary"][metric]
            modules[module][metric] += counts["count"]
            modules[module][metric + "_hit"] += counts["covered"]
    modules["Total"] = sum(modules.values(), Counter())
    if not modules["Total"]["lines"]:
        sys.exit("Hazel: empty engine coverage report")
    for metric in ("lines", "branches"):
        total = data["totals"][metric]
        if (modules["Total"][metric], modules["Total"][metric + "_hit"]) != (total["count"], total["covered"]):
            sys.exit(f"Hazel: inconsistent LLVM {metric} totals")
    return modules


def ratio(counts, metric):
    hits, total = counts[metric + "_hit"], counts[metric]
    return f"{hits}/{total} ({hits / total:.2%})" if total else "n/a"


def main(report):
    final = read_counts(report / "coverage.json")
    combined = (report / "unit.json").exists()
    unit = read_counts(report / "unit.json") if combined else final
    if unit.keys() != final.keys():
        sys.exit("Hazel: inconsistent coverage module sets")
    print("# Engine coverage:", "unit + Sandbox" if combined else "unit only")
    print()
    print("| Module | Unit lines | Combined lines | Added lines | Final branches |")
    print("|---|---:|---:|---:|---:|")
    for name in sorted(final.keys() - {"Total"}) + ["Total"]:
        before, after = unit[name], final[name]
        added = after["lines_hit"] - before["lines_hit"]
        if before["lines"] != after["lines"] or added < 0:
            sys.exit(f"Hazel: inconsistent coverage for {name}")
        total = ratio(after, "lines") if combined else "-"
        delta = str(added) if combined else "-"
        print(f'| {name} | {ratio(before, "lines")} | {total} | {delta} | {ratio(after, "branches")} |')


if __name__ == "__main__":
    main(Path(sys.argv[1]))
