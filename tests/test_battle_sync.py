from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/diagnostics"))
from compare_battle_sync import compare, read_trace, state_hash


def sample(tick, phase, action="idle", value=0, state=None, ms=0, local=None):
    return dict(tick=tick, phase=phase, ms=ms, input=[action, value],
                shared=state or {"actor_0": {"group": 1}}, local=local or {})


class BattleSyncTraceTests(unittest.TestCase):
    def test_excludes_local_mode_and_wall_clock(self):
        a = [sample(0, "baseline"), sample(0, "complete", ms=825)]
        b = [sample(0, "baseline", local={"lease_active": True}), sample(0, "complete")]
        self.assertEqual(compare(a, b)["outcome"], "matched")
        self.assertEqual(state_hash({"z": 4, "x": 6}), state_hash({"x": 6, "z": 4}))

    def test_distinguishes_readiness_from_stored_membership(self):
        left = [
            sample(0, "baseline"),
            sample(1, "input", "possess"),
            sample(1, "before_membership", "possess",
                   state={"actor_0": {"group": 1}, "native_arrived": 1}),
            sample(1, "after_membership", "possess",
                   state={"actor_0": {"group": 2}, "native_arrived": 1}),
            sample(1, "complete"),
        ]
        right = [
            sample(row["tick"], row["phase"], *row["input"],
                   state={"actor_0": {"group": 1}, "native_arrived": 0}
                   if "native_arrived" in row["shared"] else row["shared"])
            for row in left
        ]
        result = compare(left, right)
        self.assertEqual(result["outcome"], "diverged")
        self.assertEqual(result["first_divergence"]["phase"], "before_membership")
        self.assertEqual(result["first_stored_difference"]["phase"], "after_membership")
        self.assertEqual(result["first_stored_difference"]["differences"],
                         [{"field": "actor_0.group", "left": 2, "right": 1}])

    def test_reports_incomplete_and_last_checkpoint(self):
        end = [sample(0, "baseline"), sample(0, "complete")]
        partial = end[:1]
        result = compare(end, partial)
        self.assertEqual(result["outcome"], "incomplete")
        self.assertEqual(result["last_checkpoint"], [[0, "complete"], [0, "baseline"]])
        self.assertIsNone(result["first_divergence"])

    def test_rejects_different_input_even_when_state_matches(self):
        a = [sample(0, "baseline"), sample(1, "input", "possess")]
        b = [sample(0, "baseline"), sample(1, "input", "possess", 1)]
        self.assertEqual(compare(a, b)["outcome"], "input_mismatch")

    def test_rejects_invalid_checkpoint_order(self):
        import json
        trace = [sample(0, "baseline"), sample(1, "after_membership")]
        with self.assertRaisesRegex(ValueError, "Unexpected checkpoint"):
            read_trace("\n".join(map(json.dumps, trace)))
