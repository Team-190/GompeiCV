#!/usr/bin/env python3
"""Fails unless the tests ran every line, branch and condition of the libraries (docs/TESTING-AND-CI.md).

scripts/coverage.sh makes the reports and calls this. CI's lint job runs it
with --exclusions, which needs no reports: it only checks that everything left
out says why.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# The libraries. A .cpp file here that isn't in the reports counts as untested.
LIBRARY = tuple(
    f"{library.relative_to(ROOT).as_posix()}/{part}/"
    for library in sorted((ROOT / "libs").iterdir())
    for part in ("include", "src")
)

# A marker, then why: "// LCOV_EXCL_LINE: only fails when the disk is full"
MARKER = re.compile(r"LCOV_EXCL_(?:LINE|START|BR_LINE)(?P<why>.*)")

# Lines of only braces and such.
NOT_CODE = re.compile(r"[\s{}();,]*")


@dataclass
class Counted:
    """What the reports say about one file: line -> ran, branch -> taken, and
    condition -> shown to change its decision's result on its own (MC/DC)."""

    lines: dict[int, bool] = field(default_factory=dict)
    branches: dict[tuple[int, int, str], bool] = field(default_factory=dict)  # line, column, outcome
    conditions: dict[tuple[int, int, int, int], bool] = field(default_factory=dict)  # line, column, end line, which

    def line(self, number: int, ran: bool) -> None:
        self.lines[number] = self.lines.get(number, False) or ran

    def branch(self, number: int, column: int, outcome: str, taken: bool) -> None:
        # A template is reported once per type: any of them taking it counts.
        key = (number, column, outcome)
        self.branches[key] = self.branches.get(key, False) or taken

    def condition(self, number: int, column: int, end: int, which: int, shown: bool) -> None:
        key = (number, column, end, which)
        self.conditions[key] = self.conditions.get(key, False) or shown


def library_file(filename: str) -> str | None:
    """The path from the repo's root, or None if it isn't part of a library."""
    try:
        name = Path(filename).resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return None
    return name if name.startswith(LIBRARY) else None


def source_of(name: str) -> list[str]:
    return (ROOT / name).read_text(encoding="utf-8").splitlines()


def marked(source: list[str], marker: str) -> set[int]:
    """The lines a marker is about: its own, or the next if it's alone on its line."""
    return {n + text.strip().startswith("//") for n, text in enumerate(source, 1) if marker in text}


def left_out(source: list[str]) -> set[int]:
    """The lines that LCOV_EXCL_LINE, or LCOV_EXCL_START to _STOP, leave out."""
    out = marked(source, "LCOV_EXCL_LINE")
    inside = False
    for number, text in enumerate(source, 1):
        inside = inside or "LCOV_EXCL_START" in text
        if inside:
            out.add(number)
        if "LCOV_EXCL_STOP" in text:
            inside = False
    return out


def read_reports(lines: Path, branches: Path) -> dict[str, Counted]:
    files: dict[str, Counted] = {}

    name: str | None = None
    source: list[str] = []
    for text in lines.read_text(encoding="utf-8").splitlines():
        if text.startswith("SF:"):
            name = library_file(text[3:])
            if name:
                source = source_of(name)
                files.setdefault(name, Counted())
        elif text.startswith("DA:") and name:
            number, count = (int(n) for n in text[3:].split(",")[:2])
            if not NOT_CODE.fullmatch(source[number - 1]):
                files[name].line(number, count > 0)

    for entry in json.loads(branches.read_text(encoding="utf-8"))["data"][0]["files"]:
        name = library_file(entry["filename"])
        if not name:
            continue
        source = source_of(name)
        counted = files.setdefault(name, Counted())
        for number, column, _, _, true, false, *_ in entry["branches"]:
            text = source[number - 1]
            if re.search(r"\bswitch \($", text[: column - 1]) or text[column - 1 :].startswith("true)"):
                continue  # "none of the cases", which an enum's switch never takes, and "while (true)"
            counted.branch(number, column, "true", true > 0)
            if not re.match(r"case\b|default\b", text[column - 1 :]):
                counted.branch(number, column, "false", false > 0)
        for number, column, end, *_, shown in entry.get("mcdc_records", []):
            for which, each in enumerate(shown, 1):
                counted.condition(number, column, end, which, each)

    for name, counted in files.items():
        source = source_of(name)
        skip = left_out(source)
        # A decision right above left-out code can't go there either.
        no_branches = skip | marked(source, "LCOV_EXCL_BR_LINE") | {n - 1 for n in skip}
        counted.lines = {n: ran for n, ran in counted.lines.items() if n not in skip}
        counted.branches = {b: taken for b, taken in counted.branches.items() if b[0] not in no_branches}
        counted.conditions = {
            c: shown for c, shown in counted.conditions.items() if no_branches.isdisjoint(range(c[0], c[2] + 1))
        }
    return files


def ranges(numbers: list[int]) -> str:
    """[1, 2, 3, 7] -> "1-3, 7"."""
    out: list[list[int]] = []
    for n in sorted(numbers):
        if out and out[-1][1] == n - 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ", ".join(str(a) if a == b else f"{a}-{b}" for a, b in out)


def check_reports(files: dict[str, Counted]) -> list[str]:
    failures = []
    for path in sorted((ROOT / "libs").glob("*/src/**/*.cpp")):
        name = path.relative_to(ROOT).as_posix()
        if name not in files:
            failures.append(f"{name}: not in the reports, so no test runs it (is it in CMakeLists.txt?)")

    for kind in ("lines", "branches", "conditions"):
        counts = [getattr(counted, kind) for counted in files.values()]
        total = sum(map(len, counts))
        hit = sum(sum(count.values()) for count in counts)
        print(f"{kind:10} {hit:5}/{total:<5} {100 * hit / total if total else 100:6.2f}%")
        if hit < total:
            failures.append(f"{total - hit} {kind} not tested")

    for name, counted in sorted(files.items()):
        if missed := [n for n, ran in counted.lines.items() if not ran]:
            print(f"  {name}: {ranges(missed)}")
        for (number, column, outcome), taken in sorted(counted.branches.items()):
            if not taken and counted.lines.get(number, True):
                print(f"  {name}:{number}:{column}: never {outcome}")
        for (number, column, _, which), shown in sorted(counted.conditions.items()):
            if not shown and counted.lines.get(number, True):
                print(f"  {name}:{number}:{column}: condition {which} never changes the result on its own")
    if not any(counted.lines for counted in files.values()):
        failures.append("the reports have no lines of the libraries in them")
    return failures


def check_exclusions() -> list[str]:
    failures = []
    for folder in LIBRARY:
        for path in sorted((ROOT / folder).rglob("*.?pp")):
            for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
                found = MARKER.search(line)
                if found and len(re.findall(r"\w+", found["why"])) < 2:
                    failures.append(f"{path.relative_to(ROOT)}:{number}: say why this can't be tested, on the same line")
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exclusions", action="store_true", help="only check that exclusions have reasons")
    parser.add_argument("--lines", type=Path, help="from llvm-cov export -format=lcov")
    parser.add_argument("--branches", type=Path, help="from llvm-cov export -skip-functions")
    args = parser.parse_args()

    failures = check_exclusions()
    if not args.exclusions:
        if not (args.lines and args.branches):
            parser.error("--lines and --branches are both needed (or --exclusions)")
        failures += check_reports(read_reports(args.lines, args.branches))
    for failure in failures:
        print(f"error: {failure}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
