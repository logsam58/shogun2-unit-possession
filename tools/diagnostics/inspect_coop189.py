"""Count ordered Unit Possession inputs in a saved Shogun 2 multiplayer replay.

Runs offline. No player names, payload contents, Steam IDs or file paths in the
report. The gap in simulation ticks includes engine queuing and replay numbering.
It is neither a network round-trip time nor confirmation of a hit or QTE verdict.
"""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

import inspect_replay185 as replay

NAMES = "invalid hello begin release pose shot pick press cheer volley commander climb".split()
MAX_AGE = 32  # Mirrors max_age in coop_protocol181.h
WIDTHS = ((), (2,), (1, 2), (0,), (4,), (8,), (2, 3), (5,), (0,), (1,), range(1, 130), (0,))


class Seat:
    def __init__(self):
        self.counts = Counter()
        self.gaps = []
        self.batches = Counter()
        self.previous = self.pending = self.reduced = None
        self.changes = self.last_only = self.aim = self.timed = self.partial = 0
        self.previous_serial = None
        self.sequence_breaks = 0
        self.over_age = Counter()
        self.future = self.repeated_begin = self.recall = self.peak_recall = 0
        self.last_begin = self.recall_tick = None
        self.recall_count = 0

    @staticmethod
    def changed(previous, current):
        lease, keys = current
        return int(keys != (previous[1] if previous and previous[0] == lease else 0))

    def flush(self):
        if self.pending is not None:
            self.last_only += self.changed(self.reduced, self.pending)
            self.reduced = self.pending
            self.pending = None

    def accept(self, tick, words):
        _, _, _, _, serial, sent, actor, unit, generation, kind, *data = words
        if self.previous_serial is not None and serial != ((self.previous_serial + 1) & 0xffffffff or 1):
            self.sequence_breaks += 1
        self.previous_serial = serial
        self.counts[NAMES[kind]] += 1
        # Saved ticks include the game's scheduling. These counts cannot
        # establish the final disposition of a command or a failed keypress.
        if tick - sent > MAX_AGE:
            self.over_age[NAMES[kind]] += 1
        elif sent > tick:
            self.future += 1
        if kind == 2:
            identity = (*words[:4], actor, unit, generation)
            self.repeated_begin += int(identity == self.last_begin)
            self.last_begin = identity
        elif kind == 3:
            self.last_begin = None
        if kind == 10 and len(data) > 1 and data[0] == 1:
            self.recall += 1
            source = (*words[:4], sent)
            if source != self.recall_tick:
                self.recall_tick, self.recall_count = source, 0
            self.recall_count += 1
            self.peak_recall = max(self.peak_recall, self.recall_count)
        if kind == 4:
            if tick not in self.batches:
                self.flush()
            self.batches[tick] += 1
            self.gaps.append(tick - sent)
            self.pending = ((actor, unit, generation), data[0])
            self.changes += self.changed(self.previous, self.pending)
            self.previous = self.pending
            self.aim += int(bool(data[3] & 1))
            self.timed += int(bool(data[3] & 32))
        if kind == 5:
            power, = struct.unpack("<f", struct.pack("<I", data[-1]))
            self.partial += int(0.35 - 1e-6 <= power < 1)

    def report(self):
        self.flush()
        gaps = sorted(self.gaps)
        return dict(commands=dict(self.counts), sequence_breaks=self.sequence_breaks,
                    gap_over_32_ticks=dict(self.over_age), future_ticks=self.future,
                    repeated_begin=self.repeated_begin, recall_commands=self.recall,
                    max_recalls_per_source_tick=self.peak_recall,
                    aiming_poses=self.aim, timed_poses=self.timed,
                    shots=self.counts["shot"], below_full_power=self.partial,
                    qte_responses=self.counts["press"],
                    pose_tick_gap=dict(median=gaps[len(gaps)//2], p95=gaps[95*len(gaps)//100],
                                       maximum=gaps[-1]) if gaps else None,
                    poses_per_delivery=dict(sorted(Counter(self.batches.values()).items())),
                    control_changes=self.changes, changes_if_last_pose_only=self.last_only)


class Shared(replay.Summary):
    key = b"S2PB"
    max_per_tick = 8 * (6141 // 57)

    def __init__(self):
        super().__init__()
        self.players = {}
        self.builds = set()

    def frame(self, data):
        replay.require(57 <= len(data) <= 702 and data[6] == 0 and not (len(data) - 7) % 5
                       and all(data[i] == 4 for i in range(7, len(data), 5)),
                       "Malformed shared frame")
        values = [struct.unpack_from("<I", data, i+1)[0] for i in range(7, len(data), 5)]
        build, slot, nonce, _, serial = values[:5]
        kind = values[9]
        replay.require(build and slot < 8 and nonce and serial and 0 < kind < len(NAMES)
                       and len(values)-10 in WIDTHS[kind], "Invalid shared command")
        if slot not in self.players:
            self.players[slot] = Seat()
        self.builds.add(build)
        self.players[slot].accept(self.ticks, values)
        self.records += 1

    def report(self):
        info = super().report()
        return dict(saved_ticks=self.ticks, shared_commands=self.records,
                    digest_count_aligned=info["digest_count_aligned"],
                    distinct_builds=len(self.builds),
                    seats={i: player.report() for i, player in sorted(self.players.items())})


def ticks191(values):
    ordered = sorted(values)
    count = len(ordered)
    if not count:
        return {"n": 0}
    result = {"n": count, "min": ordered[0], "max": ordered[-1]}
    for rank in (50, 95, 99):
        result["p" + str(rank)] = ordered[(rank * count - 1) // 100]
    return result


class Delivery191(Shared):
    """Compare source clocks, without assuming that a saved block was a send.

    A pose can share its source tick with a changed pose or release. Compare
    only the first saved pose for that tick, in the same nonzero cohort.
    Keep all samples for the individual distributions. Never extrapolate to
    clicks, RTT, engine acceptance, displacement or a presented frame.
    """
    def __init__(self):
        super().__init__()
        self.pose_first = {}
        self.deliveries = {}
        self.modes = {}
        self.known = {}
        self.mode_ages = {}

    def frame(self, data):
        super().frame(data)
        build, seat, nonce, cohort, _, source, actor, unit, lease, kind = (
            struct.unpack_from("<I", data, 8 + 5 * i)[0] for i in range(10))
        self.known.setdefault(seat, set()).add(self.ticks)
        if source > self.ticks:
            return
        identity = (seat, nonce, cohort, lease, actor, unit)
        if kind == 2:
            self.modes[identity] = "horse" if (
                len(data) == 67 or struct.unpack_from("<I", data, 58)[0]) else "foot"
        if kind == 3:
            self.modes.pop(identity, None)
        if kind != 4 or not cohort:
            return
        age = self.ticks - source
        mode = self.modes.get(identity, "unknown")
        self.mode_ages.setdefault((seat, mode), []).append(age)
        window = (build, cohort, source)
        self.pose_first.setdefault(window, {}).setdefault(seat, self.ticks)
        self.deliveries.setdefault((build, cohort, self.ticks), {}).setdefault(seat, []).append(source)

    def report(self):
        result = super().report()
        rows = {}
        for seat, player in self.players.items():
            delivery = sorted(self.known[seat])
            spacings = [y - x for x, y in zip(delivery, delivery[1:])]
            ages = [d for d in player.gaps if d >= 0]
            buckets = Counter((d + 2) // 3 for d in ages)
            rows[seat] = dict(
                all_pose_ticks=ticks191(ages),
                pose_by_begin={key: ticks191(self.mode_ages.get((seat, key), ()))
                               for key in ("foot", "horse", "unknown")},
                receive_bands_of_three=dict(sorted(buckets.items())),
                identified_delivery_intervals=ticks191(spacings),
                not_multiple_of_three=sum(1 for d in spacings if d % 3))
        result["delivery191"] = dict(
            units="native simulation ticks. Band k covers 3k-2 through 3k. Band 0 is same tick.",
            scope="Saved sender stamp to ordered reader only. No confirmed send, actor or display time.",
            seats=rows)
        if (len(rows) == 2 and len(self.builds) == 1 and
                not any(p.sequence_breaks or p.future for p in self.players.values())):
            a, b = sorted(rows)
            joined = [values[a] - values[b] for values in self.pose_first.values()
                      if a in values and b in values]
            steady = []
            for stamps in self.deliveries.values():
                if a not in stamps or b not in stamps:
                    continue
                if all(len(z) == 3 and z[1] == z[0] + 1 and z[2] == z[1] + 1
                       for z in (stamps[a], stamps[b])):
                    steady.append(stamps[b][-1] - stamps[a][-1])
            result["delivery191"]["paired_pose"] = dict(
                seats_in_subtraction_order=[a, b],
                arrival_difference_same_source_tick=ticks191(joined),
                difference_counts=dict(sorted(Counter(joined).items())),
                age_difference_same_delivery_three_consecutive_each=ticks191(steady),
                three_each_counts=dict(sorted(Counter(steady).items())))
        return result


def inspect(data, delivery=False):
    return replay.inspect(data, summary=Delivery191 if delivery else Shared)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("replay", type=Path)
    parser.add_argument("--delivery", action="store_true", help="Show three-tick bands and matched sender ticks")
    args = parser.parse_args()
    try:
        with args.replay.open("rb") as stream:
            result = inspect(stream.read(replay.CAP + 1), delivery=args.delivery)
        print(json.dumps(result, indent=2))
        return 0
    except (ValueError, struct.error, OSError) as error:
        print(getattr(error, "strerror", None) or str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
