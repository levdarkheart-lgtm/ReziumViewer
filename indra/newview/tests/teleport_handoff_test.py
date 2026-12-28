#!/usr/bin/env python3
"""Exercise the actual display, cleanup and delayed event dispatch under ASan/UBSan."""
import argparse
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="use production bodies from an earlier revision")
    args = parser.parse_args()

    def read(name):
        if args.revision:
            return subprocess.check_output(
                ["git", "show", f"{args.revision}:indra/newview/{name}"],
                cwd=HERE, text=True)
        return (HERE.parent / name).read_text()

    def extract(source, begin, end):
        start = source.index(begin)
        return source[start:source.index(end, start) + len(end)]

    display = read("llviewerdisplay.cpp")
    poll = read("lleventpoll.cpp")
    source = (HERE / "teleport_handoff_fixture.cpp").read_text()
    replacements = {
        "STATE": extract(read("llagent.h"), "enum ETeleportState", "\n    };"),
        "CLEANUP": extract(read("llagent.cpp"), "void LLAgent::cleanup()", "\n}"),
        "BASE": extract(display, "constexpr F32 TELEPORT_EXPIRY =", ";"),
        "ATTACHMENTS": extract(display, "constexpr F32 TELEPORT_EXPIRY_PER_ATTACHMENT =", ";"),
        "EXPIRY": extract(display, "static F32 teleport_expiry_time()", "\n}"),
        "DISPLAY": extract(display, "static void update_tp_display(bool minimized)", "\n}"),
        "HANDLER": extract(poll, "void LLEventPollImpl::handleMessage(", "\n    }"),
        "WORK": extract(poll, "work = [", "\n                                };"),
    }
    # Keep the original member declaration, including whether it requires a live object.
    declaration = poll.index("handleMessage(")
    replacements["DECLARATION"] = poll[poll.rindex("\n", 0, declaration):poll.index(";", declaration)+1]
    for name, body in replacements.items():
        marker = f"// @{name}@"
        if source.count(marker) != 1:
            raise ValueError(f"Missing fixture marker {marker}")
        source = source.replace(marker, body)

    with tempfile.TemporaryDirectory(prefix="rezium-handoff-") as directory:
        cpp = Path(directory) / "handoff.cpp"
        exe = cpp.with_suffix("")
        cpp.write_text(source)
        subprocess.run(["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                        "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                        "-fno-omit-frame-pointer", "-g", str(cpp), "-o", str(exe)], check=True)
        failures = []
        for group in ("teardown", "arrival", "dispatch"):
            result = subprocess.run([str(exe), group])
            if result.returncode:
                failures.append(group)
        if failures:
            raise SystemExit("Failed handoff checks: " + ", ".join(failures))


if __name__ == "__main__":
    main()
