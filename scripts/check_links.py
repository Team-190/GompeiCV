#!/usr/bin/env python3
"""Checks that relative links in the Markdown files lead to a file, and to a heading in it.

Usage: scripts/check_links.py [folder]    (default: the repo)
Web links aren't checked, so that CI doesn't fail when someone else's site is down.
"""

import re
import sys
import urllib.parse
from pathlib import Path

SKIP = re.compile(r"\..+|build|cmake-build-.*|node_modules")  # folders
LINK = re.compile(r"\[[^\]]*\]\(\s*<?([^)\s>]+)>?[^)]*\)")
FENCE = re.compile(r"^(```|~~~).*?^\1", re.M | re.S)


def anchors(text):
    """The heading anchors GitHub makes: lower case, no punctuation, spaces to hyphens."""
    found, seen = set(), {}
    for heading in re.findall(r"^#{1,6}\s+(.+?)\s*#*$", FENCE.sub("", text), re.M):
        heading = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading)
        slug = re.sub(r"[^\w\- ]", "", heading.lower()).replace(" ", "-")
        count = seen.get(slug, 0)
        seen[slug] = count + 1
        found.add(f"{slug}-{count}" if count else slug)
    return found


def main():
    if len(sys.argv) > 1 and sys.argv[1] in ("-h", "--help"):
        print(__doc__.strip())
        return 0
    root = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).parent.parent).resolve()
    files = [
        f
        for f in sorted(root.rglob("*.md"))
        if not any(SKIP.fullmatch(part) for part in f.relative_to(root).parts[:-1])
    ]
    checked = broken = 0
    for file in files:
        # Blank out code, keeping the line numbers.
        text = FENCE.sub(lambda m: "\n" * m[0].count("\n"), file.read_text(encoding="utf-8"))
        text = re.sub(r"`[^`\n]*`", "", text)
        for match in LINK.finditer(text):
            link = urllib.parse.unquote(match[1])
            if re.match(r"[a-z][a-z0-9+.-]*:", link, re.I):
                continue
            checked += 1
            path, _, anchor = link.partition("#")
            target = (root / path.lstrip("/") if path.startswith("/") else file.parent / path) if path else file
            problem = None
            if not target.exists():
                problem = "no such file"
            elif anchor and target.suffix == ".md" and anchor not in anchors(target.read_text(encoding="utf-8")):
                problem = "no such heading"
            if problem:
                broken += 1
                line = text.count("\n", 0, match.start()) + 1
                print(f"{file.relative_to(root)}:{line}: {problem}: {link}")
    print(f"{checked} links in {len(files)} files, {broken} broken")
    return 1 if broken or not files else 0


if __name__ == "__main__":
    sys.exit(main())
