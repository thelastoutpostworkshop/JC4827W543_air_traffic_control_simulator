"""Build and exercise the firmware renderer on a PC, with no connected board."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
SIZE = (480, 272)
FLIGHTS = {"none": -1, "ACA452": 0, "WJA217": 1, "AFR831": 2, "check": 3, "bench": 9, "updates": 10}


def build(developer=False):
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
    if developer:
        target = target.replace("out/radar", "out/radar-dev")
    sources = [p.relative_to(ROOT).as_posix() for folder in ("graphics", "simulation", "input", "audio", "gameplay")
               for p in sorted((ROOT / "src" / folder).glob("*.cpp"))]
    subprocess.run([*launcher, compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Itests/stubs",
                    f"-DATC_DEVELOPER_MODE={int(developer)}",
                    "src/hardware/Logbook.cpp", "tests/storage.cpp", "tests/drill_results.cpp", "tests/release.cpp",
                    "tests/desktop.cpp", "tests/traffic.cpp", "tests/runway.cpp", "tests/wave.cpp", "tests/radio.cpp",
                    "tests/rush.cpp", "tests/separation.cpp", "tests/shift.cpp",
                    "tests/shift_track.cpp", "tests/shift_labels.cpp", "tests/weather.cpp", "tests/canvas.cpp", "tests/tiles.cpp",
                    "tests/label_motion.cpp", "tests/performance.cpp", "tests/diversion.cpp",
                    "tests/priority.cpp", "tests/mayday.cpp", "tests/timetables.cpp", "tests/recording.cpp",
                    "tests/career.cpp", "tests/intro_audio.cpp", "tests/resistive_touch.cpp",
                    *sources, "-o", target], cwd=ROOT, check=True)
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
    version = next(line.split('"')[1] for line in (ROOT / 'src/Version.h').read_text().splitlines()
                   if line.startswith('#define ATC_VERSION '))
    root.title(f"Tower Control | {version}")
    display = tk.Label(root, bd=0, highlightthickness=0)
    display.pack()
    start = time.monotonic()
    contact = (-1, -1)

    def move(event):
        nonlocal contact
        contact = (max(0, min(event.x, 479)), max(0, min(event.y, 271)))

    def press(event):
        move(event)
        paint()

    def release(event):
        nonlocal contact
        move(event)
        paint()
        contact = (-1, -1)
        paint()

    def paint():
        nonlocal selected
        now = ms + int((time.monotonic()-start)*1000)
        selected, data = render(proc, now, selected, contact)
        image = tk.PhotoImage(data=b"P6\n480 272\n255\n"+data, format="PPM")
        display.configure(image=image)
        display.image = image

    def redraw():
        paint()
        root.after(33, redraw)

    display.bind("<ButtonPress-1>", press)
    display.bind("<B1-Motion>", move)
    display.bind("<ButtonRelease-1>", release)
    root.resizable(False, False)
    redraw()
    root.mainloop()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--developer", action="store_true", help="Include renderer benchmarks and diagnostics tools")
    parser.add_argument("--test", action="store_true", help="Run the scene checks and exit")
    parser.add_argument("--snapshot", type=Path, help="Write a PNG instead of opening a window")
    samples = parser.add_mutually_exclusive_group()
    samples.add_argument("--radio-demo", type=Path, help="Export all nine pilots and both tower warnings as a WAV")
    samples.add_argument("--intro-demo", type=Path, help="Export the startup music as a WAV file")
    parser.add_argument("--ms", type=int, default=0)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--close-pair", action="store_true", help="Start two aircraft 20 pixels apart")
    mode.add_argument("--shift", action="store_true", help="Start the scored three-minute shift")
    mode.add_argument("--home", action="store_true", help="Start on the airport selection screen")
    parser.add_argument("--flight", choices=FLIGHTS, default="none")
    args = parser.parse_args()
    if args.ms < 0:
        parser.error("--ms must be non-negative")
    if not args.developer and (args.close_pair or args.flight in ("bench", "updates")):
        parser.error("Use --developer for the close pair and benchmark screens")
    exe = build(args.developer)
    if args.test:
        subprocess.run([*exe, "--test"], cwd=ROOT, check=True)
        return
    if args.radio_demo or args.intro_demo:
        import wave
        demo = "--intro-demo" if args.intro_demo else "--radio-demo"
        pcm = subprocess.check_output([*exe, demo], cwd=ROOT)
        with wave.open(str(args.intro_demo or args.radio_demo), "wb") as wav:
            wav.setparams((2, 2, 48000, 0, "NONE", "uncompressed"))
            wav.writeframes(pcm)
        return
    if args.close_pair:
        exe.append("--close-pair")
    if args.shift:
        exe.append("--shift")
    if args.home:
        exe.append("--home")
    with subprocess.Popen(exe, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        if args.snapshot:
            from PIL import Image
            _, data = render(proc, args.ms, FLIGHTS[args.flight])
            Image.frombytes("RGB", SIZE, data).save(args.snapshot)
        else:
            interactive(proc, args.ms, FLIGHTS[args.flight])


if __name__ == "__main__":
    main()
