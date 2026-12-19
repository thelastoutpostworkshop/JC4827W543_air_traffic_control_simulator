"""Build and exercise the firmware renderer on a PC, with no connected board."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
SIZE = (480, 272)
FLIGHTS = {"none": -1, "ACA452": 0, "WJA217": 1, "AFR831": 2, "check": 3}


def build():
    out = ROOT / "out"
    out.mkdir(exist_ok=True)
    compiler = shutil.which("g++") or shutil.which("clang++")
    if compiler:
        launcher = []
        target = "out/radar.exe" if sys.platform == "win32" else "out/radar"
    elif sys.platform == "win32" and shutil.which("wsl"):
        launcher = ["wsl.exe", "-d", "Ubuntu-24.04", "-e"]
        compiler, target = "g++", "out/radar"
    else:
        raise SystemExit("Install a C++17 compiler (g++ or clang++) to build the preview.")
    sources = [p.relative_to(ROOT).as_posix() for folder in ("graphics", "simulation")
               for p in sorted((ROOT / "src" / folder).glob("*.cpp"))]
    subprocess.run([*launcher, compiler, "-std=c++17", "-O2", "-Wall", "-Wextra",
                    "tests/desktop.cpp", *sources, "-o", target], cwd=ROOT, check=True)
    return launcher + [target]


def render(proc, ms, selected, tap=(-1, -1)):
    proc.stdin.write(f"{ms} {selected} {tap[0]} {tap[1]}\n".encode())
    proc.stdin.flush()
    result = int(proc.stdout.readline())
    data = proc.stdout.read(SIZE[0] * SIZE[1] * 3)
    if len(data) != SIZE[0] * SIZE[1] * 3:
        raise RuntimeError("Incomplete desktop frame")
    return result, data


def interactive(proc, ms, selected):
    import tkinter as tk
    root = tk.Tk()
    root.title("Port Alder | Loop 1")
    display = tk.Label(root, bd=0, highlightthickness=0)
    display.pack()
    start = time.monotonic()
    tap = (-1, -1)

    def click(event):
        nonlocal tap
        tap = (event.x, event.y)

    def redraw():
        nonlocal selected, tap
        now = ms + int((time.monotonic()-start)*1000)
        selected, data = render(proc, now, selected, tap)
        tap = (-1, -1)
        image = tk.PhotoImage(data=b"P6\n480 272\n255\n"+data, format="PPM")
        display.configure(image=image)
        display.image = image
        root.after(33, redraw)

    display.bind("<Button-1>", click)
    root.resizable(False, False)
    redraw()
    root.mainloop()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true", help="Run the scene checks and exit")
    parser.add_argument("--snapshot", type=Path, help="Write a PNG instead of opening a window")
    parser.add_argument("--ms", type=int, default=11000)
    parser.add_argument("--flight", choices=FLIGHTS, default="none")
    args = parser.parse_args()
    exe = build()
    if args.test:
        subprocess.run([*exe, "--test"], cwd=ROOT, check=True)
        return
    with subprocess.Popen(exe, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        if args.snapshot:
            from PIL import Image
            _, data = render(proc, args.ms, FLIGHTS[args.flight])
            Image.frombytes("RGB", SIZE, data).save(args.snapshot)
        else:
            interactive(proc, args.ms, FLIGHTS[args.flight])


if __name__ == "__main__":
    main()
