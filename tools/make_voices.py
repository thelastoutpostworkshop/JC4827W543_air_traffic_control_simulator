"""Generate the built-in Port Alder and Lake Haven voices and optional microSD pack.

Use kokoro-onnx 0.6.1 plus the v1.0 int8 ONNX model and voices file from
https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0
Place both model files under out/speech/. Only generated speech ships.
"""
from pathlib import Path
from io import BytesIO
import wave
import zipfile
import zlib
import numpy as np
from kokoro_onnx import Kokoro

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "out" / "speech"
SRC = ROOT / "src" / "audio"
# The first three pilots keep their existing recordings. Each new voice gets
# its own file prefix so older cards cannot supply another pilot's callsign.
PILOTS = [
    ("ACA452", 0, "af_heart",    "Air Canada four five two.",  "arrival"),
    ("JBU624", 3, "am_fenrir",   "Jet Blue six two four.",     "arrival"),
    ("UAL385", 4, "bf_emma",     "United three eight five.",   "arrival"),
    ("DAL790", 5, "am_puck",     "Delta seven niner zero.",    "arrival"),
    ("WJA217", 1, "am_michael",  "West Jet two one seven.",    "departure"),
    ("POE348", 6, "bf_isabella", "Porter three four eight.",   "departure"),
    ("AAL785", 7, "am_onyx",     "American seven eight five.", "departure"),
    ("FFT212", 8, "af_bella",    "Frontier two one two.",      "departure"),
    ("AFR831", 2, "bm_george",   "Air France eight three one.", "overflight"),
]
TOWER = "af_kore"
ARRIVAL = {
    "Inbound": "Port Alder tower, requesting landing, runway zero seven.",
    "Hold": "Entering the hold.",
    "Rejoin": "Back on approach. Request landing.",
    "Land": "Cleared to land, runway zero seven.",
    "Vacated": "Runway vacated.",
    "LowFuel": "Minimum fuel. Request priority landing.",
    "LakeInbound": "Lake Haven tower, requesting landing, runway one two.",
    "LakeLand": "Cleared to land, runway one two.",
}
DEPARTURE = {
    "Ready": "Tower, ready for departure, runway zero seven.",
    "Wait": "Holding short of runway zero seven.",
    "Takeoff": "Cleared for takeoff, runway zero seven.",
    "Airborne": "Airborne, climbing to three thousand.",
    "LakeReady": "Ready for departure, runway one two.",
    "LakeWait": "Holding short of runway one two.",
    "LakeTakeoff": "Cleared for takeoff, runway one two.",
}
OVERFLIGHT = {
    "Contact": "Port Alder tower, crossing your sector.",
    "Mayday": "Mayday!",
    "PriorityRequest": "Request priority landing.",
    "PriorityLand": "Cleared to land, zero seven.",
}
PHRASES = {"arrival": ARRIVAL, "departure": DEPARTURE, "overflight": OVERFLIGHT}
NUMBERS = {f"D{i}": word + "." for i, word in
           enumerate("Zero One Two Three Four Five Six Seven Eight Niner".split())}
NUMBERS.update(Heading="Heading.", Altitude="Altitude.", Speed="Speed.",
               Thousand="Thousand.", Half="Five hundred.")

# Some isolated words acquire extra syllables. For these takes, give the
# model a second word and cut before it. Times are milliseconds into the
# untrimmed v1.0 output. Recheck the demo if changing model, voice or speed.
CONTEXT_END_MS = {
    "V7D1": 495, "V7D2": 480, "V7D3": 515, "V7D4": 530, "V7D5": 580,
    "V7D6": 485, "V7D7": 565, "V7D8": 455, "V7D9": 605,
    "V7Heading": 600, "V7Speed": 560, "V4Thousand": 695, "V6Thousand": 680,
}
# Remove breath sounds and false starts at the end of short British takes.
TRIM_END_MS = {
    "V4D0": 650, "V4D1": 610, "V4D2": 580, "V4D3": 610, "V4D4": 570,
    "V4D5": 620, "V4D6": 525, "V4D7": 640, "V4D8": 550, "V4D9": 730,
    "V4Heading": 670, "V4Speed": 660, "V4Half": 890,
    "V6D1": 450, "V6D2": 425, "V6D4": 560, "V6D6": 470, "V6D8": 480,
}


def prefix(i):
    return "" if i < 3 else f"V{i}"


def recordings():
    assert len({v for _, _, v, _, _ in PILOTS} | {TOWER}) == len(PILOTS) + 1
    assert sorted(i for _, i, *_ in PILOTS) == list(range(len(PILOTS)))
    for code, i, voice, text, _ in PILOTS:
        yield code, prefix(i) + code, voice, text, 1.13
    for _, i, voice, _, role in sorted(PILOTS, key=lambda p: p[1]):
        for word, text in NUMBERS.items():
            name = f"V{i}{word}"
            yield name, name, voice, text + (" Over." if name in CONTEXT_END_MS else ""), 1.23
        for word, text in PHRASES[role].items():
            name = prefix(i) + word
            speed = 1.32 if word in ("Mayday", "PriorityRequest", "PriorityLand") else 1.13
            yield name, name, voice, text, speed
    yield "TrafficAlert", "TrafficAlert", TOWER, "Traffic! Traffic!", 1.13
    yield "RunwayAlert", "RunwayAlert", TOWER, "Runway conflict!", 1.13


def process(samples):
    # Band-limit before decimation. A little compression preserves quiet
    # consonants on a small speaker without clipping the louder syllables.
    t = np.arange(-120, 121)
    def lowpass(freq):
        r = 2 * freq / 24000
        return r * np.sinc(t * r) * np.hamming(len(t))
    x = np.convolve(samples, lowpass(3420) - lowpass(265), mode="same")
    hot = np.flatnonzero(np.abs(x) > 0.012 * np.max(np.abs(x)))
    x = x[max(0, hot[0] - 500):hot[-1] + 850]
    x = np.tanh(x * (0.30 / np.sqrt(np.mean(x*x))))
    fade = np.linspace(0, 1, 180)
    x[:180] *= fade
    x[-180:] *= fade[::-1]
    return x


def wav(x, hd):
    data = BytesIO()
    with wave.open(data, "wb") as f:
        f.setnchannels(1)
        # The radio filter cuts off at 3.42 kHz. At 12 kHz the complete
        # 16-bit pack fits in PSRAM alongside the three framebuffers.
        f.setframerate(12000 if hd else 8000)
        f.setsampwidth(2 if hd else 1)
        if hd:
            f.writeframes(np.rint(x[::2] * 32767).astype("<i2").tobytes())
        else:
            f.writeframes(np.rint(x[::3] * 127 + 128).astype("u1").tobytes())
    return data.getvalue()


def main():
    model = Kokoro(str(CACHE / "kokoro-v1.0.int8.onnx"), str(CACHE / "voices-v1.0.bin"))
    lines = ['// Generated by tools/make_voices.py', '#include "Clips.h"', 'namespace radio {']
    names = []
    clips = list(recordings())
    assert len({c[0] for c in clips}) == len({c[1] for c in clips}) == len(clips) < 256
    pack = ROOT / "extras" / "PortAlder-HD.zip"
    pack.parent.mkdir(exist_ok=True)
    # Preserve the timestamps of unchanged WAVs when adding a new call.
    previous = {}
    if zipfile.is_zipfile(pack):
        with zipfile.ZipFile(pack) as old:
            previous = {info.filename: info for info in old.infolist()}
    total = hd_total = 0
    temporary = pack.with_suffix(".zip.tmp")
    with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for name, stem, voice, text, speed in clips:
            lang = "en-gb" if voice.startswith("b") else "en-us"
            saved = CACHE / f"{voice}-{text}-{speed}.npy"
            if not saved.exists():
                raw, rate = model.create(text, voice=voice, speed=speed, lang=lang, trim=False)
                assert rate == 24000
                np.save(saved, raw)
            samples = np.load(saved)
            end = CONTEXT_END_MS.get(name, TRIM_END_MS.get(name))
            x = process(samples[:24 * end] if end else samples)
            if name in CONTEXT_END_MS:
                x = np.pad(x, (0, 1440))  # Leave 60 ms for the word to end.
            print(f"{name}: {len(x)/24000:.2f}s", flush=True)
            assert 0.08 < len(x)/24000 < 5
            filename = f"PortAlder/{stem}.wav"
            hd = wav(x, True)
            hd_total += len(hd)
            info = previous.get(filename)
            archive.writestr(info if info and info.CRC == zlib.crc32(hd) else filename, hd)
            blob = wav(x, False)
            total += len(blob)
            lines.append(f'static const char clip{name}[] =')
            for left in range(0, len(blob), 48):
                row = "".join(f"\\{b:03o}" for b in blob[left:left+48])
                lines.append(f'"{row}"')
            lines[-1] += ";"
            names.append(f'    {{"{stem}", reinterpret_cast<const uint8_t*>(clip{name}), sizeof(clip{name})-1}},')
    lines += ['const Asset assets[ClipCount] = {', *names, '};', '} // namespace radio']
    if hd_total > 5 * 1024 * 1024:
        raise ValueError("HD clips exceed the 5 MiB voice pack budget")
    temporary.replace(pack)
    print(f"{len(names)} clips, {total} bytes in flash, {hd_total} bytes in PSRAM for HD")
    (SRC / "Clips.cpp").write_text("\n".join(lines)+"\n", encoding="ascii")
    tags = ",\n    ".join(c[0] for c in clips)
    fields = ",\n         ".join(", ".join(w[0].lower() + w[1:] for w in group)
                                for group in PHRASES.values())
    pilots = []
    for code, i, voice, _, role in PILOTS:
        numbers = [f"Clip::V{i}{w}" for w in ("D0", "Heading", "Altitude", "Speed", "Thousand", "Half")]
        pilots.append(f'    {{"{code}", ' + ", ".join(numbers) + f', // {voice}')
        for group_role, group in PHRASES.items():
            row = [f"Clip::{prefix(i)}{w}" if group_role == role else "Clip::Count" for w in group]
            pilots.append("     " + ", ".join(row) + ",")
        pilots.append("    },")
    table = "\n".join(pilots)
    (SRC / "Clips.h").write_text(f'''// Generated by tools/make_voices.py
#pragma once
#include "Wave.h"
namespace radio {{
enum class Clip : uint8_t {{
    {tags},
    Count
}};
constexpr int ClipCount=int(Clip::Count);
extern const Asset assets[ClipCount];

// The first clips are callsigns in this order. Count marks an unused phrase.
struct Pilot {{
    const char* code;
    Clip digits, heading, altitude, speed, thousand, half;
    Clip {fields};
}};
inline constexpr Pilot pilots[] = {{
{table}
}};
constexpr int PilotCount=sizeof(pilots)/sizeof(pilots[0]);
}} // namespace radio
''', encoding="ascii")


if __name__ == "__main__":
    main()
