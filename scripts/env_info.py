import os
import platform
import re
import subprocess
import sys
from importlib.metadata import version

os.makedirs("results", exist_ok=True)


def run(cmd):
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=30).stdout
        return out.strip()
    except Exception:
        return "unknown"


flags = "unknown"
with open("build.bat") as f:
    for line in f:
        m = re.match(r"set FLAGS=(.*)", line.strip())
        if m:
            flags = m.group(1)

cpu = run(["powershell", "-Command", "(Get-CimInstance Win32_Processor).Name"])
ram = run(["powershell", "-Command",
           "[math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory/1GB,1)"])
gpp = run(["g++", "--version"]).splitlines()
pkgs = ["pandas", "scipy", "matplotlib", "numpy"]

lines = [
    "OS: " + platform.platform(),
    "CPU: " + cpu,
    "cores (logical): " + str(os.cpu_count()),
    "RAM (GB): " + ram,
    "compiler: " + (gpp[0] if gpp else "unknown"),
    "flags: " + flags,
    "python: " + sys.version.split()[0],
    "fastfilter_cpp commit: 7c5bf187d5096ccbcec6a16e02975d0af3328b01",
]
lines += [p + ": " + version(p) for p in pkgs]

with open("results/env.txt", "w") as f:
    f.write("\n".join(lines) + "\n")

with open("requirements.txt", "w") as f:
    for p in pkgs:
        f.write(p + "==" + version(p) + "\n")

print("\n".join(lines))
