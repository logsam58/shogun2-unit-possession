import copy
import unittest

from tools.diagnostics.compare_campaign181 import compare


def handoff(who, tick=100, cohort=777):
    header = [0, 72, tick, 9, 1, 3, 3, 3, 123, cohort, 2, 36, 34, 1, 1, 0, 20325]
    actor = [0, 73, tick, 10, 1, 1, 0, 7, 3, 0, 0, 1500, 4500, 600, 12300, 144, 0]
    return {"format": "shogun2-testing-codex-handoff", "schema": 2,
            "game_pid": who, "game_start_filetime": 120, "battle_index": who,
            "engine_disk_sha256": "a"*64, "loaded_adapter_backing_sha256": "b"*64,
            "events": [header, actor]}


class CampaignDiagnostics(unittest.TestCase):
    def test_compares_the_same_tick_and_cohort_only(self):
        host, peer = handoff(1), handoff(2)
        peer["events"] = handoff(2, tick=80)["events"] + peer["events"]
        result = compare(host, peer)
        self.assertEqual(result["outcome"], "matched_samples")
        self.assertEqual(result["paired_ticks_compared"], 1)
        self.assertEqual(result["soldier_samples_compared"], 1)
        self.assertEqual(compare(host, handoff(2, tick=103))["outcome"], "no_shared_ticks")
        self.assertEqual(compare(host, handoff(2, cohort=3))["outcome"], "no_shared_ticks")

    def test_reports_input_then_state(self):
        first, second = handoff(1), handoff(2)
        second["events"][1][11] ^= 1
        result = compare(first, second)
        self.assertEqual(result["outcome"], "soldier_difference")
        self.assertEqual(result["first_difference"]["field"], "x_bits")
        second["events"][0][16] ^= 1
        result = compare(first, second)
        self.assertEqual(result["outcome"], "input_difference")
        self.assertEqual(result["first_difference"]["field"], "input_digest")

    def test_lost_samples_and_overhead(self):
        first, second = handoff(1), handoff(2)
        second["events"].pop()
        self.assertEqual(compare(first, second)["outcome"], "inputs_only")
        self.assertEqual(compare(first, second)["missing_soldier_samples"], 1)
        second["events"].clear()
        self.assertEqual(compare(first, second)["outcome"], "no_confirmed_pair")
        second["shared_commands"] = {"incompatible": 3}
        self.assertEqual(compare(first, second)["outcome"], "different_builds")

    def test_no_approval_from_same_or_incompatible_record(self):
        first, second = handoff(1), handoff(2)
        self.assertEqual(compare(first, copy.deepcopy(first))["outcome"], "same_process")
        second["events"][0][7] = 1
        self.assertEqual(compare(first, second)["outcome"], "no_confirmed_pair")
        second["engine_disk_sha256"] = "c"*64
        self.assertEqual(compare(first, second)["outcome"], "different_builds")

    def test_rejects_garbled_numeric_record(self):
        good = handoff(1)
        for bad in ([1, 2], [None]*17, [False]*17, [-1]*17, [2**32]*17):
            with self.assertRaises(ValueError):
                compare(good, dict(handoff(2), events=[bad]))
