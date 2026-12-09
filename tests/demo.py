#!/usr/bin/env python3
"""Drive at_modem_server through a pseudo-terminal and print the dialogue.

The server is Linux-only (termios), so this script uses Python's ``pty``
module instead of a real serial port. It starts the server on one side of a
pseudo-terminal pair, sends AT commands through the other side and prints the
responses.
"""

import os
import pty
import select
import signal
import subprocess
import sys
import time


def read_response(master: int, command: str, quiet: float = 0.15,
                  limit: float = 1.0, strip_command: bool = True) -> list[str]:
    deadline = time.monotonic() + limit
    last_data = time.monotonic()
    data = b""
    while time.monotonic() < deadline:
        ready, _, _ = select.select([master], [], [], 0.05)
        if ready:
            try:
                chunk = os.read(master, 4096)
            except OSError:
                break
            if chunk:
                data += chunk
                last_data = time.monotonic()
        elif time.monotonic() - last_data > quiet:
            break

    text = data.decode(errors="replace").replace("\r\n", "\n").replace("\r", "\n")
    lines = [line for line in text.split("\n") if line]
    if strip_command and lines and lines[0] == command:
        lines = lines[1:]
    return lines


def transact(master: int, command: str) -> list[str]:
    os.write(master, (command + "\r").encode())
    return read_response(master, command)


def main() -> int:
    binary = sys.argv[1] if len(sys.argv) > 1 else "./build/at_modem_server"
    config = sys.argv[2] if len(sys.argv) > 2 else "config.txt"

    master, slave = pty.openpty()
    device = os.ttyname(slave)
    process = subprocess.Popen(
        [binary, device, config],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        time.sleep(0.3)
        transact(master, "ATE0")  # quiet mode: the modem does not echo commands

        print(f"$ {binary} {device} {config}")
        print(f"[modem] listening on {device}\n")
        for command in ["AT", "ATI", "AT+CPIN", "AT+COPS", "AT+FOO"]:
            print(f"> {command}")
            for line in transact(master, command):
                print(f"  {line}")

        print("\n> ATE1")
        for line in transact(master, "ATE1"):
            print(f"  {line}")
        print("> AT")
        os.write(master, b"AT\r")
        for line in read_response(master, "AT", quiet=0.3, strip_command=False):
            print(f"  {line}")
        print("  (echo is back: the modem repeats the command and then replies)")
    finally:
        process.send_signal(signal.SIGTERM)
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
        os.close(master)
        os.close(slave)
    return 0


if __name__ == "__main__":
    sys.exit(main())
