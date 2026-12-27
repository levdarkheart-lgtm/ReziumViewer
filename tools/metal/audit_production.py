#!/usr/bin/env python3
"""Check new production branches and shared switches against a Git base."""
import argparse
from collections import defaultdict
from itertools import groupby
from pathlib import Path
import re
import subprocess
import sys

from audit_gl import EXTENSIONS, TEST_DIRS, VENDORED, submodule_paths, tokenize

ROOT = Path(__file__).resolve().parents[2]
HUNK = re.compile(rb"^@@ -[0-9,]+ \+(\d+)(?:,(\d+))? @@", re.MULTILINE)
# Only literal conditions. A real feature expression can contain a literal.
LITERALS = {"0", "1", "false", "true"}
# Viewer globals, class switches and named feature constants. Ordinary local
# boolean values and numerical tuning constants are outside this check.
SWITCH = re.compile(
    r"\bbool (?:\w+ :: )*((?:[gs][A-Z]\w*|(?:USE|ENABLE|DISABLE|SHOW|ALLOW|FORCE)_\w+)) "
    r"(?:= |\{ )(true|false)(?: \})? ;"
)
WRITE = re.compile(r"\b(\w+) = (\w+|[^\s])")
RATIONALE = re.compile(r"^\s*// (?:Controlled by|Fixed policy) \S.+\S\s*$")


def literal_branches(tokens, changed):
    """Match complete conditions, including multiline C++ and parenthesized directives."""
    for i, t in enumerate(tokens):
        if t.text not in {"if", "elif"}:
            continue
        directive = i > 0 and tokens[i - 1].text == "#" and tokens[i - 1].logical_line == t.logical_line
        j = i + 1
        if not directive and j < len(tokens) and tokens[j].text == "constexpr":
            j += 1
        start = j
        while j < len(tokens) and tokens[j].text == "(":
            j += 1
        depth = j - start
        if j == len(tokens) or tokens[j].text not in LITERALS or (not directive and not depth):
            continue
        end = j + 1 + depth
        if end > len(tokens) or any(x.text != ")" for x in tokens[j + 1:end]):
            continue
        if directive and (tokens[end - 1].logical_line != t.logical_line or
                          (end < len(tokens) and tokens[end].logical_line == t.logical_line)):
            continue
        if any(x.line in changed for x in tokens[i:end]):
            yield t.line


def changed_sources(root, base):
    root = root.resolve()

    def git(*args):
        return subprocess.check_output(["git", "--literal-pathspecs", *args], cwd=root, stderr=subprocess.PIPE)

    rev = git("rev-parse", "--verify", "--end-of-options", base + "^{commit}").strip().decode()
    diff = ("diff", "--no-ext-diff", "--no-textconv", "--no-color", "--no-renames", "--diff-filter=AMT")
    paths = git(*diff, "--name-only", "-z", rev, "--", "indra").split(b"\0")
    submodules = submodule_paths(root)
    for raw in paths:
        if not raw:
            continue
        path = Path(raw.decode())
        if (path.suffix.lower() not in EXTENSIONS | {".metal"} or
                set(path.parts) & (VENDORED | TEST_DIRS) or
                any(parent.as_posix() in submodules for parent in path.parents)):
            continue
        if (root / path).is_symlink() or not (root / path).resolve().is_relative_to(root):
            raise ValueError(f"{path} is a symlink, unable to review production source")
        patch = git(*diff, "-U0", rev, "--", str(path))
        changed = set()
        for start, count in HUNK.findall(patch):
            changed.update(range(int(start), int(start) + int(count or 1)))
        if changed:
            yield path, (root / path).read_text(encoding="utf-8"), changed


def audit(sources):
    issues, switches = [], []
    writes = defaultdict(set)
    for path, text, changed in sources:
        tokens, errors = tokenize(text)
        issues.extend(f"{path}: {error}" for error in errors)
        for line in literal_branches(tokens, changed):
            issues.append(f"{path}:{line} remove the literal branch and keep the supported code")
        lines = text.splitlines()
        for _, group in groupby(tokens, key=lambda token: token.logical_line):
            row = list(group)
            code = " ".join("LITERAL" if t.kind in {"string", "char"} else t.text for t in row)
            for name, value in WRITE.findall(code):
                writes[name].add(value)
            if not any(t.line in changed for t in row):
                continue
            line = row[0].line
            location = f"{path}:{line}"
            for name, value in SWITCH.findall(code):
                if line < 2 or not RATIONALE.fullmatch(lines[line - 2]):
                    switches.append((location, name, value))
    for location, name, value in switches:
        if not writes[name] - {value}:
            issues.append(f"{location} {name} has no other visible value. Remove the dormant path "
                          "or identify its control or safety reason per docs/QUALITY.md")
    return issues


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", required=True, help="Base revision for the tracked working tree")
    args = parser.parse_args()
    try:
        issues = audit(changed_sources(ROOT, args.base))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"Production review incomplete. {error}", file=sys.stderr)
        return 2
    for issue in issues:
        print(issue, file=sys.stderr)
    print(f"Production review against {args.base} found {len(issues)} issue(s)")
    return int(bool(issues))


if __name__ == "__main__":
    raise SystemExit(main())
