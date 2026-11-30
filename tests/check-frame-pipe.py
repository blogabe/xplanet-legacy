#!/usr/bin/env python3
"""Smoke-test the one-shot PNG stream; no wallpaper changes or GUI needed."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

renderer, assets = (str(Path(value).resolve()) for value in sys.argv[1:])
with tempfile.TemporaryDirectory(prefix="xplanet-frame-pipe.") as scratch:
    env = dict(os.environ, HOME=scratch, LC_ALL="C")

    def run(*args):
        return subprocess.run(
            [renderer, *args], cwd=scratch, env=env,
            capture_output=True, timeout=30,
        )

    assert b"Frame pipe: 1" in run("-version").stdout
    args = ("-searchdir", assets, "-target", "earth", "-projection", "rectangular",
            "-date", "20261125.120000", "-verbosity", "2")
    out = run("--frame-pipe", "160x80", *args, "-geometry", "120x60-60-30")
    assert out.returncode == 0, out.stderr
    assert out.stdout[:8] == b"\x89PNG\r\n\x1a\n"
    assert out.stdout[12:16] == b"IHDR"
    assert struct.unpack(">II", out.stdout[16:24]) == (160, 80)
    assert out.stdout[-8:] == b"IEND\xaeB\x60\x82"
    assert not list(Path(scratch).iterdir())
    for extra in (("-post_command", "touch unexpected"), ("-output", "frame.png"),
                  ("-num_times", "2"), ("-geometry", "99999x99999"),
                  ("-timewarp", "1")):
        rejected = run("--frame-pipe", "160x80", *args, *extra)
        assert rejected.returncode != 0, extra
        assert not rejected.stdout, extra
    assert not list(Path(scratch).iterdir())
    normal = run(*args, "-geometry", "160x80", "-num_times", "1",
                 "-output", "file.png")
    assert normal.returncode == 0, normal.stderr
    assert list(Path(scratch).glob("file*.png"))
print("Frame pipe and ordinary file output checks passed.")
