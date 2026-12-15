#!/usr/bin/env python3
"""Smoke-test the one-shot PNG stream; no wallpaper changes or GUI needed."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

def pixels(png):
    """Decode the renderer's non-interlaced 8-bit RGB wire format."""
    assert png[:8] == b"\x89PNG\r\n\x1a\n"
    cursor, idat, end = 8, [], False
    while cursor < len(png):
        size, kind = struct.unpack_from(">I4s", png, cursor)
        data = png[cursor + 8 : cursor + 8 + size]
        crc = struct.unpack_from(">I", png, cursor + 8 + size)[0]
        assert zlib.crc32(kind + data) == crc
        cursor += 12 + size
        if kind == b"IHDR":
            width, height, depth, colors, comp, filters, interlace = struct.unpack(">IIBBBBB", data)
            assert (depth, colors, comp, filters, interlace) == (8, 2, 0, 0, 0)
        elif kind == b"IDAT":
            idat.append(data)
        elif kind == b"IEND":
            assert cursor == len(png) and size == 0
            end = True
            break
    assert end
    unpacked = zlib.decompress(b"".join(idat))
    stride = width * 3
    assert len(unpacked) == height * (stride + 1)
    prior, rows = bytearray(stride), []
    for offset in range(0, len(unpacked), stride + 1):
        mode = unpacked[offset]
        row = bytearray(unpacked[offset + 1 : offset + 1 + stride])
        for i in range(stride):
            x = row[i - 3] if i >= 3 else 0
            y = prior[i]
            z = prior[i - 3] if i >= 3 else 0
            if mode == 4:
                p = x + y - z
                guess = min((x, y, z), key=lambda n: abs(p - n))
            else:
                guess = (0, x, y, (x + y) // 2)[mode]
            row[i] = (row[i] + guess) & 255
        rows.append(bytes(row))
        prior = row
    return width, height, rows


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
            "-date", "20261125.120000", "-background", "black", "-verbosity", "2")
    out = run("--frame-pipe", "160x80", *args, "-geometry", "120x60-60-30")
    assert out.returncode == 0, out.stderr
    width, height, clipped = pixels(out.stdout)
    source = run("--frame-pipe", "160x80", *args, "-geometry", "120x60+0+0")
    assert source.returncode == 0, source.stderr
    sw, sh, source_rows = pixels(source.stdout)
    assert (width, height, sw, sh) == (160, 80, 160, 80)
    assert any(any(row[60:360]) for row in source_rows[10:60])
    # Far-edge offsets (-60,-30) place the rendered rectangle at (-20,-10).
    for y, row in enumerate(clipped):
        expected = source_rows[y + 10][60:360] if y < 50 else b""
        assert row == expected.ljust(480, b"\x00"), y
    repeated = run("--frame-pipe", "160x80", *args,
                   "-geometry", "120x60-60-30", "-geometry", "120x60")
    top_left = run("--frame-pipe", "160x80", *args, "-geometry", "120x60")
    assert repeated.returncode == top_left.returncode == 0
    assert pixels(repeated.stdout) == pixels(top_left.stdout)
    assert not list(Path(scratch).iterdir())
    for extra in (("-post_command", "touch unexpected"), ("-output", "frame.png"),
                  ("-num_times", "2"), ("-geometry", "99999x99999"),
                  ("-timewarp", "1"), ("-print_ephemeris",), ("-wait", "1"),
                  ("-unknown-flag",), ("-help",)):
        rejected = run("--frame-pipe", "160x80", *args, *extra)
        assert rejected.returncode != 0, extra
        assert not rejected.stdout, extra
    assert not list(Path(scratch).iterdir())
    read_end, write_end = os.pipe()
    os.close(read_end)
    with os.fdopen(write_end, "wb") as sink:
        failed_write = subprocess.run(
            [renderer, "--frame-pipe", "160x80", *args], cwd=scratch,
            env=env, stdout=sink, stderr=subprocess.PIPE, timeout=30,
        )
    assert failed_write.returncode > 0, failed_write
    assert b"Cannot write the --frame-pipe PNG" in failed_write.stderr
    assert not list(Path(scratch).iterdir())
    satdir = Path(scratch, "satellites")
    satdir.mkdir()
    Path(satdir, "frameside.tle").write_bytes(Path(assets, "satellites", "iss.tle").read_bytes())
    Path(satdir, "frameside").write_text(
        "25544 trail={ground,0,1,1} trail_output=unexpected.trace\n"
    )
    config = Path(scratch, "frame.conf")
    config.write_text("[earth]\nsatellite_file=frameside\n")
    side_effect = run("--frame-pipe", "160x80", *args, "-searchdir", scratch,
                      "-config", str(config))
    assert side_effect.returncode > 0, side_effect
    assert b"trail_output is not available" in side_effect.stderr
    assert not side_effect.stdout and not Path(scratch, "unexpected.trace").exists()
    normal = run(*args, "-geometry", "160x80", "-num_times", "1",
                 "-output", "file.png")
    assert normal.returncode == 0, normal.stderr
    assert list(Path(scratch).glob("file*.png"))
print("Frame pipe and ordinary file output checks passed.")
