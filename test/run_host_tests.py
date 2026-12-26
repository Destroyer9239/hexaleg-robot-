"""Compile real control code with fake Arduino IO; no simulator/screen required."""
import importlib.util
from pathlib import Path
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
out = root / ".pio/host-tests"
out.mkdir(parents=True, exist_ok=True)
exe = out / "walking.exe"


def compiler():
    """Zig on Windows (or wherever it is installed), else the system C++ compiler."""
    if importlib.util.find_spec("ziglang"):
        command = [sys.executable, "-m", "ziglang", "c++"]
        return command + (["-target", "x86_64-windows-gnu"] if sys.platform == "win32" else [])
    for name in ("c++", "g++", "clang++"):
        if path := shutil.which(name):
            return [path]
    raise SystemExit("No C++ compiler found. Run: pip install ziglang==0.16.0")


command = [*compiler(), "-std=c++17", "-O0", "-Itest/host", "-Iinclude",
           "test/host/walking.cpp", "src/Leg.cpp", "src/Hexapod.cpp", "-o", str(exe)]
log_path = out / "compile.log"
with log_path.open("w", encoding="utf-8") as log:
    result = subprocess.run(command, cwd=root, stdout=log, stderr=subprocess.STDOUT)
if result.returncode:
    print(log_path.read_text(encoding="utf-8", errors="replace")[-8000:])
    raise SystemExit(f"Host compilation failed; full log: {log_path}")
subprocess.run([str(exe)], cwd=root, check=True)
