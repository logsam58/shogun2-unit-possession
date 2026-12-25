"""Read-only replay diagnostic using constructed CAAB data only."""
from pathlib import Path
import math
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "diagnostics"))
import inspect_replay185 as inspect185


def length(value):
    parts = [value & 127]
    while value >= 128:
        value >>= 7
        parts.append(128 | (value & 127))
    return bytes(reversed(parts))


def record(index, body, many=False):
    if many:
        return (struct.pack("<BHB", 0xE0, index, 0) + length(len(body)) +
                b"\x01" + body)
    return struct.pack("<BHB", 0xA0, index, 0) + length(len(body)) + body


def sample(queue, ticks=1, decoy=b""):
    names = list(inspect185.QUEUE)
    table = struct.pack("<H", len(names))
    for name in names:
        table += struct.pack("<H", len(name)) + name
    table += bytes(8)
    commands = b"\x46" + length(len(queue)) + queue
    tick = b"\x06\x00\x06\x64\x12" + record(4, commands)
    inner = record(3, length(len(tick)) + tick, True)
    inner += b"\x48" + length(4 * (ticks + 1)) + bytes(4 * (ticks + 1))
    if decoy:
        inner += b"\x46" + length(len(decoy)) + decoy
    root = record(0, record(1, record(2, inner)))
    return b"\xca\xab\0\0" + bytes(8) + struct.pack("<I", len(root) + 16) + root + table


def frame(tag=32, version=3, tick=1, actor=0, station=0, y=1.5):
    return (b"\x2e\x00" + inspect185.KEY +
            struct.pack("<BBBIIIffHBfffH", 0, version, tag, tick, actor, 1, 0., 1.,
                        station, 0, y, 1., -.05, 0))


class RecordTests(unittest.TestCase):
    def test_record_names_match_native_enum(self):
        native = ROOT / "native/outputs/shogun2-accuracy90-preview/src/exact_replay_carrier147.h"
        text = re.sub("//[^\n]*", "", native.read_text(encoding="utf-8-sig"))
        body = text.split("enum class Kind : uint8_t {")[1].split("};")[0]
        names = [name.split("=")[0].strip().removesuffix("185")
                 for name in body.split(",") if name.strip()]
        self.assertEqual(inspect185.KINDS, names)
        self.assertEqual(inspect185.FRAME.size + 6, 46)

    def test_legacy_and_native_only(self):
        regular = b"\x07\x00\x12\x34\x56\x78\x00"
        self.assertFalse(inspect185.inspect(sample(regular, decoy=frame()))["records"])
        info = inspect185.inspect(sample(regular + frame(1, 2, actor=55)))
        self.assertTrue(info["digest_count_aligned"])
        self.assertFalse(info["has_eye_view"])
        self.assertEqual(info["format_counts"], {2: 1})

    def test_land_and_cannon(self):
        result = inspect185.inspect(sample(frame()))
        self.assertEqual(result["eye_segments"], 1)
        self.assertEqual(result["kinds"], {"land_eye": 1})
        result = inspect185.inspect(sample(frame(33, station=1), ticks=2))
        self.assertTrue(result["has_eye_view"])
        self.assertEqual(result["cannon_eye_ticks"], 1)
        self.assertFalse(result["digest_count_aligned"])

    def test_invalid_or_duplicate_records(self):
        for bad in (frame(version=5), frame(version=2), frame(tick=8), frame(station=1),
                    frame(0), frame(120), frame(y=math.nan), frame() + frame(33),
                    frame()[:-1], b"\0" * 7, frame(1, actor=1) * 65):
            with self.assertRaises(ValueError):
                inspect185.inspect(sample(bad))

    def test_file_limits(self):
        original = sample(frame())
        for end in (0, 13, 20, 36, len(original) - 1):
            with self.assertRaises(ValueError):
                inspect185.inspect(original[:end])
        with self.assertRaises(ValueError):
            inspect185.inspect(original + b"bad")


if __name__ == "__main__":
    unittest.main()
