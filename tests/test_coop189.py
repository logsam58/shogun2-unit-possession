"""Shared queues are counted without copying identity or aim data into the report."""
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "diagnostics"))
import inspect_coop189 as coop
import inspect_replay185 as solo
from test_replay185 import frame, sample


def packet(serial, kind, data, slot=0):
    words = (10, slot, 1234567, 77, serial, 0, 0, 2, 19, kind, *data)
    return struct.pack("<H4sB", len(words)*5+7, b"S2PB", 0) + b"".join(
        struct.pack("<BI", 4, word) for word in words)


class CoopTests(unittest.TestCase):
    def test_last_pose_loss(self):
        data = sample(packet(1, 4, (1, 0, 0, 32)) + packet(2, 4, (0, 0, 0, 17)) +
                      packet(4, 7, (35, 1, 2, 1, 12000)) + packet(1, 5, [0]*7+[0x3f000000], 1))
        self.assertEqual(solo.inspect(data)["records"], 0)
        result = coop.inspect(data)
        a, b = result["seats"][0], result["seats"][1]
        self.assertNotIn("1234567", str(result))
        self.assertEqual(result["shared_commands"], 4)
        self.assertEqual((a["aiming_poses"], a["timed_poses"], a["shots"]), (1, 1, 0))
        self.assertEqual((a["sequence_breaks"], a["qte_responses"]), (1, 1))
        self.assertEqual(a["pose_tick_gap"]["median"], 1)
        self.assertEqual((a["control_changes"], a["changes_if_last_pose_only"]), (2, 0))
        self.assertEqual((b["shots"], b["below_full_power"]), (1, 1))

    def test_only_native_queues(self):
        decoy = packet(1, 4, (1, 0, 0, 32))
        self.assertEqual(coop.inspect(sample(frame(), decoy=decoy))["shared_commands"], 0)
        self.assertEqual(solo.inspect(sample(frame(), decoy=decoy))["records"], 1)

    def test_coop_delays_and_entries(self):
        seat = coop.Seat()
        def add(serial, sent, kind, *data, cohort=391438):
            seat.accept(91, (10, 1, 2345678, cohort, serial, sent, 55, 77, 6, kind, *data))
        add(1, 59, 2, 0)  # Age 32 is still within the receiver window.
        add(2, 59, 2, 0)
        add(3, 59, 3)
        add(4, 59, 2, 0)
        add(5, 59, 2, 0, cohort=78)
        add(6, 58, 10, 1, 234567)
        add(7, 58, 10, 2, 83)
        add(8, 58, 10, 1, 234567)
        add(9, 60, 10, 1, 53)
        add(10, 92, 4, 0, 0, 0, 32)
        result = seat.report()
        self.assertEqual(result["gap_over_32_ticks"], {"commander": 3})
        self.assertEqual(result["future_ticks"], 1)
        self.assertEqual(result["repeated_begin"], 1)
        self.assertEqual((result["recall_commands"], result["max_recalls_per_source_tick"]), (3, 2))
        for value in ("234567", "391438"):
            self.assertNotIn(value, str(result))

    def test_bad_shape(self):
        for part in (packet(1, 4, (1,)), packet(1, 5, [0]*8, slot=8),
                     packet(1, 12, ()), packet(1, 7, [0]*5)[:-1]):
            with self.assertRaises(ValueError):
                coop.inspect(sample(part))
