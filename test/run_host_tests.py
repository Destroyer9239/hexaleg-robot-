"""Compile real control code with fake Arduino IO; no simulator/screen required."""
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
out = root / ".pio/host-tests"
out.mkdir(parents=True, exist_ok=True)
exe = out / "walking.exe"
command = [sys.executable, "-m", "ziglang", "c++", "-target", "x86_64-windows-gnu",
                "-std=c++17", "-O0", "-Itest/host", "-Iinclude",
                "test/host/walking.cpp", "src/Leg.cpp", "src/Hexapod.cpp", "-o", str(exe)]
log_path = out / "compile.log"
with log_path.open("w", encoding="utf-8") as log:
    result = subprocess.run(command, cwd=root, stdout=log, stderr=subprocess.STDOUT)
if result.returncode:
    print(log_path.read_text(encoding="utf-8", errors="replace")[-8000:])
    raise SystemExit(f"Host compilation failed; full log: {log_path}")
subprocess.run([str(exe)], cwd=root, check=True)
