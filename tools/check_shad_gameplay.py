"""Run a private shadPS4 gameplay fixture and verify the guest's completion record."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time

CASES = {
    "intro": (1000, ()),
    "controlled": (1000, ("play-controlled-script-demo",)),
    "jumps": (1380, ("play-guard-jump-demo",)),
    "stairs": (1880, ("play-guard-stair-demo",)),
    "message": (1880, ("play-guard-stair-demo", "play-controlled-script-demo", "play-message-demo")),
    "message-trace": (1880, ("play-guard-stair-demo", "play-controlled-script-demo", "play-message-demo", "play-trace-input")),
    "controlled-stairs": (1880, ("play-guard-stair-demo", "play-controlled-script-demo")),
}


def route_completed(case, lines):
    if case in ("controlled-stairs", "message", "message-trace"):
        expected = [r"City1 objectives tick=\d+ rows=5", r"City1 objectives tick=\d+ rows=12"]
        if case in ("message", "message-trace"):
            expected.extend([r"City1 objective input tick=\d+ prompt_row=80",
                             r"City1 message action tick=\d+ action=1552"])
        if case == "message-trace":
            expected.insert(-1, r"global input tick=\d+ before=1 after=2 dazed=1 timer=0 .+")
        remaining = iter(lines)
        for pattern in expected:
            if not any(re.fullmatch(pattern, line) for line in remaining):
                return False
        if case in ("message", "message-trace"):
            return True
    if case in ("stairs", "controlled-stairs"):
        return any(re.fullmatch(r"City1 stairs leg=2 rest_ticks=60 airborne_ticks=0 center=.+", line)
                   for line in lines)
    if case == "jumps":
        return any(re.fullmatch(r"frames=1380 vertices=\d+ ticks=1380 jumps=4 landings=5 position=.+", line)
                   for line in lines)
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("emulator", type=Path)
    parser.add_argument("case", choices=CASES)
    parser.add_argument("--app", type=Path, default=Path("media/extracted/app"))
    parser.add_argument("--eboot", type=Path, default=Path("build/gpu-ps4/runtime/eboot.bin"))
    parser.add_argument("--output", type=Path, default=Path("build/shad-checks"))
    parser.add_argument("--config", type=Path, help="optional emulator config.json to copy")
    parser.add_argument("--silent", action="store_true", help="Use SDL dummy audio in the emulator process")
    parser.add_argument("--timeout", type=int, default=420)
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    app = args.app.resolve(strict=True)
    scene = (app / "pc/3dxprj/S1R4.3dx").resolve(strict=True)
    emulator = args.emulator.resolve(strict=True)
    args.output.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix=args.case+"-", dir=args.output.resolve()))
    root = run / "app0"
    root.mkdir()
    user = run / "user"
    (user / "data").mkdir(parents=True)
    # A new shadPS4 profile otherwise offers to migrate the desktop user's saves.
    for directory in ("savedata", "trophy", "inputs"):
        (user / "home" / "1000" / directory).mkdir(parents=True)
    if args.config:
        shutil.copyfile(args.config, user / "config.json")
    (root / "app").symlink_to(app, target_is_directory=True)
    (root / "S1R4.3dx").symlink_to(scene)
    elf = root / "eboot.bin"
    shutil.copyfile(args.eboot, elf)
    ticks, markers = CASES[args.case]
    for flag in ("play-demo", "play-intro-demo", "play-intro-long", *markers):
        (root / flag).touch()
    print(run, flush=True)
    guest = user / "data/messiah-gpu.log"
    emulator_log = run / "shad.log"
    guest_exit_code = None
    timed_out = False
    emulator_memory = []
    with emulator_log.open("wb") as log, emulator_log.open("rb") as monitor:
        environment = os.environ.copy()
        if args.silent:
            environment.update(SDL_AUDIO_DRIVER="dummy", SDL_AUDIODRIVER="dummy")
        process = subprocess.Popen([emulator, "--override-root", root, "-g", elf],
                                   cwd=run, env=environment, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        started = time.monotonic()
        deadline = started + args.timeout
        next_sample = started
        tail = b""
        try:
            while process.poll() is None:
                now = time.monotonic()
                if now >= next_sample:
                    try:
                        status = Path(f"/proc/{process.pid}/status").read_text()
                    except (FileNotFoundError, ProcessLookupError):
                        status = ""
                    rss = re.search(r"^VmRSS:\s+(\d+) kB", status, re.M)
                    if rss:
                        emulator_memory.append(dict(seconds=round(now-started,1), rss_kib=int(rss[1])))
                    next_sample = now + 5
                tail = (tail + monitor.read(262144))[-262200:]
                exit_record = re.search(rb"Exiting with status code (-?\d+)(?=[^0-9])", tail)
                if exit_record:
                    guest_exit_code = int(exit_record[1])
                    break
                if time.monotonic() >= deadline:
                    timed_out = True
                    break
                time.sleep(0.3)
        finally:
            if process.poll() is None:
                if guest_exit_code is not None:
                    # The guest has exited. This emulator can rapidly allocate
                    # memory in its remaining frontend during shutdown.
                    process.kill()
                    process.wait()
                else:
                    process.terminate()
                    try:
                        process.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait()
        code = process.returncode
    lines = guest.read_text(errors="replace").splitlines() if guest.exists() else []
    completed = f"native_play_demo=PASS ticks={ticks} resets=0 grounded=1"
    stop_markers = ("resident script stop actor=", "effect script stop actor=", "resident action script stop actor=")
    stops = [line for line in lines if any(marker in line for marker in stop_markers)]
    # Action-script diagnostics are printed on stdout and reach the emulator
    # log even when the guest's separate gameplay log has no matching entry.
    with emulator_log.open(errors="replace") as log:
        for line in log:
            if guest_exit_code is None:
                exit_record = re.search(r"Exiting with status code (-?\d+)\b", line)
                if exit_record:
                    guest_exit_code = int(exit_record[1])
            if any(marker in line for marker in stop_markers):
                stops.append(line.rstrip())

    passed = not timed_out and (guest_exit_code == 0 or (guest_exit_code is None and code == 0)) and completed in lines and not stops
    passed = passed and route_completed(args.case, lines)
    result = dict(case=args.case, passed=passed, emulator_exit=code, guest_exit_confirmed=guest_exit_code is not None, guest_exit_code=guest_exit_code, timed_out=timed_out, sha256=hashlib.sha256(elf.read_bytes()).hexdigest(),
                  completion=[line for line in lines if line.startswith("native_play_demo=")],
                  script_stops=stops, emulator_memory=emulator_memory, frame_windows=[line for line in lines if line.startswith("frame_window ")])
    (run / "result.json").write_text(json.dumps(result, indent=2)+"\n")
    print(json.dumps(result))
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
