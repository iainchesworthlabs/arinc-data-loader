# SPDX-License-Identifier: GPL-3.0-or-later
"""Asking a program to stop from a caller that has no console.

A window on Windows has no console, and Ctrl-Break reaches a program's group only through one
(docs/platform-abstraction.md, "Area 5: processes"). adl_process_child's `supervise` step is the caller: it starts
another copy through adl::platform::Processes, waits for its first line, asks it to stop and says how it ended.
This test starts that caller in each way a caller can be started, and checks what the request did:

  - with the console of whatever runs this test (a terminal, or none when a service runs it)
  - on Windows: with no console at all (DETACHED_PROCESS), and with a console that has no window
    (CREATE_NO_WINDOW), which is the two ways a window of the product is started

and for a program that handles the request (it says "bye" and ends with 0) and one that does not (the system ends it).

    python test_no_console.py <adl_process_child>
"""

from __future__ import annotations

import os
import subprocess
import sys

DETACHED_PROCESS = 0x00000008
CREATE_NO_WINDOW = 0x08000000
# The status of a program that did not handle Ctrl-Break, as the signed int that adl::platform reports.
STATUS_CONTROL_C_EXIT = -1073741510


def run(program: str, creationflags: int, script: list[str]) -> tuple[int, str]:
    kwargs = {}
    if os.name == "nt":
        kwargs["creationflags"] = creationflags
    done = subprocess.run(
        [program, "supervise", program, *script],
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        timeout=90,
        **kwargs,
    )
    return done.returncode, done.stdout.replace("\r", "")


def main() -> int:
    program = sys.argv[1]
    ways = [("the console of the test", 0)]
    if os.name == "nt":
        ways += [("no console", DETACHED_PROCESS), ("a console with no window", CREATE_NO_WINDOW)]

    failures: list[str] = []

    def check(way: str, what: str, condition: bool, output: str) -> None:
        if not condition:
            failures.append(f"{way}, {what}:\n{output}")

    for way, flags in ways:
        code, output = run(program, flags, ["on-stop", "bye", "0", "out", "ready", "wait"])
        print(f"[{way}] handled:\n{output}")
        check(way, "the supervisor ended with 0", code == 0, output)
        check(way, "the request was sent", "request_stop: ok\n" in output, output)
        check(way, "the program handled it and ended with 0", "exit: signalled=0 code=0\n" in output, output)
        check(way, "the program said bye after ready", "output: ready\nbye\n" in output, output)

        code, output = run(program, flags, ["out", "ready", "wait"])
        print(f"[{way}] not handled:\n{output}")
        check(way, "the supervisor ended with 0 (unhandled)", code == 0, output)
        check(way, "the request was sent (unhandled)", "request_stop: ok\n" in output, output)
        ended_by_the_system = STATUS_CONTROL_C_EXIT if os.name == "nt" else 15
        check(
            way,
            "the system ended the program that did not handle it",
            f"exit: signalled=1 code={ended_by_the_system}\n" in output,
            output,
        )

    if failures:
        print("\nFAILED:\n" + "\n---\n".join(failures))
        return 1
    print("ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
