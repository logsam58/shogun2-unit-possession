"""Count Unit Possession records in a Shogun 2 single-player replay.

Reads one classic CAAB replay locally. It does not extract names, input,
positions or timestamps. A count proves a record is present in the file.
In-game synchronization still requires an actual replay comparison.
"""
from __future__ import annotations

import argparse
from collections import Counter
import json
import math
from pathlib import Path
import struct
import sys

FRAME = struct.Struct("<BBBIIIffHBIIIH")
KEY = bytes.fromhex("e14750a3")
KINDS = """motion create_squad retire_squad transfer_member insert_member remove_member
cancel_formation_task reselect_main reform_unit officer_slot detach_begin detach_end
gait_cancel_idle gait_mode gait_pose mounted_motion gait_stop gait_horse gait_step gait_stance
land_ticket land_pose land_shot land_aim land_shot_end
sea_duty sea_motion sea_action sea_station sea_shot sea_face land_eye sea_eye
duel duel_target duel_phase duel_hold duel_align duel_finish owner charge
wall_route wall_step wall_mode""".split()
CAP = 128 * 1024 * 1024
EMPIRE = (b"root", b"BATTLE_REPLAY", b"EMPIRE_REPLAY")
TICK = EMPIRE + (b"SAVED_TICK",)
QUEUE = TICK + (b"QUEUES",)
SCALAR = dict(enumerate([1, 1, 2, 4, 8, 1, 2, 4, 8, 4, 8, 8, 12, 4, 4, 2], 1))
SCALAR.update({0x12: 0, 0x13: 0, 0x14: 0, 0x15: 0, 0x16: 1, 0x17: 2, 0x18: 3,
               0x19: 0, 0x1A: 1, 0x1B: 2, 0x1C: 3, 0x1D: 0, 0x21: 4, 0x23: 1,
               0x24: 2, 0x25: 4})
ARRAY = {key + 0x40: width for key, width in SCALAR.items() if key <= 16}
ARRAY.update({0x56: 1, 0x57: 2, 0x58: 3, 0x5A: 1, 0x5B: 2, 0x5C: 3})


def require(condition, message):
    if not condition:
        raise ValueError(message)


class Reader:
    def __init__(self, data):
        self.data = memoryview(data)
        self.pos = 0
        self.limit = len(data)

    def take(self, size):
        start = self.pos
        self.pos += size
        require(self.pos <= self.limit, "Truncated CAAB record")
        return self.data[start:self.pos]

    def number(self, size):
        return int.from_bytes(self.take(size), "little")

    def length(self):
        value = 0
        for _ in range(5):
            part = self.number(1)
            value = (value << 7) | (part & 127)
            if part < 128 and value < 1 << 32:
                return value
        raise ValueError("Invalid CAAB length")


class Summary:
    key = KEY
    max_per_tick = 64

    def __init__(self):
        self.ticks = self.queues = self.records = self.eye_ticks = 0
        self.seats = self.sequences = 0
        self.digests = None
        self.kinds = Counter()
        self.versions = Counter()
        self.actors = set()
        self.last_eye = None

    def group(self, group):
        require(len(group) >= 2 and group[0][0] == group[1][0] == 6, "Invalid saved tick")
        repeat = group[0][1][0]
        self.ticks += repeat or 1
        require(self.ticks <= 180000, "Unsupported replay duration")
        blocks = [value for tag, value in group if tag == 0x46]
        require(len(blocks) <= 8 and not (repeat and blocks), "Invalid queue count")
        before = self.records
        for data in blocks:
            require(len(data) <= 20480, "Unsupported command queue size")
            self.queues += 1
            while data:
                size = int.from_bytes(data[:2], "little")
                require(7 <= size <= len(data), "Invalid native command length")
                if data[2:6] == self.key:
                    self.frame(data[:size])
                data = data[size:]
        require(self.records - before <= self.max_per_tick and self.records <= 720000, "Too many possession records")

    def frame(self, data):
        require(len(data) == FRAME.size + 6, "Wrong possession record length")
        flag, version, tag, tick, actor, unit, x, z, mode, boundary, a, b, c, order = FRAME.unpack_from(data, 6)
        require(flag == 0 and version in (2, 3), "Unknown possession record version")
        require(1 <= tag <= (15 if version == 2 else len(KINDS)), "Unknown possession record kind")
        require(tick == self.ticks and unit and math.isfinite(x) and math.isfinite(z),
                "Possession record is out of step or invalid")
        name = KINDS[tag - 1]
        if name in ("land_eye", "sea_eye"):
            y, yaw, pitch = struct.unpack_from("<fff", data, 32)
            require(not order and not boundary and mode <= int(name == "sea_eye") and
                    max(abs(x), abs(z)) <= 100000 and abs(y) <= 100000 and
                    abs(yaw) <= 3.142 and abs(pitch) <= 1.571, "Invalid eye pose")
            eye = (name, unit, actor, mode)
            require(not self.last_eye or self.last_eye[0] != tick, "Multiple eye poses in one tick")
            if self.last_eye != (tick - 1, eye):
                self.sequences += 1
            self.last_eye = (tick, eye)
            self.eye_ticks += 1
            self.seats += mode
        self.actors.add((unit, actor))
        self.versions[version] += 1
        self.kinds[name] += 1
        self.records += 1

    def report(self):
        require(self.digests is not None and self.ticks > 0, "Missing native replay data")
        return dict(ticks=self.ticks, queues=self.queues, native_digest_entries=self.digests,
                    digest_count_aligned=self.digests == self.ticks + 1,
                    records=self.records, format_counts=dict(self.versions), kinds=dict(self.kinds),
                    distinct_record_subjects=len(self.actors), eye_ticks=self.eye_ticks,
                    eye_segments=self.sequences, cannon_eye_ticks=self.seats,
                    has_eye_view=self.eye_ticks > 0)


def inspect(data, summary=Summary):
    require(len(data) <= CAP, "File too large for the local diagnostic")
    reader = Reader(data)
    require(reader.take(4) == b"\xca\xab\0\0", "Expected a classic CAAB battle replay")
    reader.take(8)
    table = reader.number(4)
    require(16 < table < reader.limit, "Invalid name table")
    reader.pos = table
    names = [bytes(reader.take(reader.number(2))) for _ in range(reader.number(2))]
    # Strings are irrelevant to this diagnostic. Check bounds without decoding.
    for width in (2, 1):
        count = reader.number(4)
        require(count <= min(1_000_000, (reader.limit - reader.pos) // 6), "Invalid string count")
        for _ in range(count):
            reader.take(reader.number(2) * width + 4)
    require(not any(reader.take(reader.limit - reader.pos)), "Unexpected bytes after string tables")
    reader.pos, reader.limit = 16, table
    result = summary()

    def node(parent, group=None):
        require(len(parent) <= 64, "Excessive nesting")
        marker = reader.number(1)
        if marker & 0x80:
            if not parent or marker & 0x20:
                index = reader.number(2)
                reader.take(1)
            else:
                index = (marker & 1) << 8 | reader.number(1)
            require(index < len(names), "Invalid record name")
            path = parent + (names[index],)
            size = reader.length()
            nested = marker & 0x40
            count = reader.length() if nested else 1
            end, outer = reader.pos + size, reader.limit
            require(end <= outer and (not nested or count <= size), "Invalid CAAB record bounds")
            reader.limit = end
            for _ in range(count):
                length = reader.length() if nested else size
                reader.limit = reader.pos + length
                require(reader.limit <= end, "Truncated record group")
                fields = [] if path == TICK else group
                while reader.pos < reader.limit:
                    node(path, fields)
                if path == TICK:
                    result.group(fields)
                reader.limit = end
            require(reader.pos == end, "Unexpected bytes in record")
            reader.limit = outer
        elif marker in SCALAR:
            value = reader.take(SCALAR[marker])
            if group is not None and parent == TICK and len(group) < 2:
                group.append((marker, value))
        elif marker in ARRAY:
            size = reader.length()
            require(size % ARRAY[marker] == 0, "Misaligned array")
            value = reader.take(size)
            if parent == QUEUE and group is not None and marker == 0x46:
                require(len(group) < 10, "Excessive queue count")
                group.append((marker, value))
            if parent == EMPIRE and marker == 0x48:
                require(result.digests is None, "Duplicate native digest array")
                result.digests = size // 4
        else:
            raise ValueError("Unsupported CAAB field")

    node(())
    require(reader.pos == table, "Incomplete replay tree")
    return result.report()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("replay", type=Path)
    args = parser.parse_args()
    try:
        with args.replay.open("rb") as stream:
            data = stream.read(CAP + 1)
        print(json.dumps(inspect(data), indent=2))
        return 0
    except (OSError, ValueError, struct.error) as error:
        print(getattr(error, "strerror", None) or str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
