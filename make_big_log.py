"""Writes a large log file, to compare the speed with 1 thread and with more."""
import random
import sys

lines = int(sys.argv[1]) if len(sys.argv) > 1 else 2_000_000
random.seed(1)
services = ["web", "login", "orders", "payment", "email"]
levels = ["INFO"] * 8 + ["WARN", "ERROR"]

with open("big.log", "w", encoding="utf-8", newline="\n") as file:
    for i in range(lines):
        second = i * 86_400 // lines
        time = f"2026-12-20 {second // 3600:02}:{second // 60 % 60:02}:{second % 60:02}"
        file.write(f"{time} {random.choice(levels)} {random.choice(services)} Request {i} was handled\n")

print(f"Wrote big.log with {lines:,} lines")
