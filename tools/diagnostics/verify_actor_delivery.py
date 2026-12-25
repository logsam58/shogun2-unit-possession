"""Deliver one replica's native actor orders to two isolated engine processes."""

import argparse
from contextlib import ExitStack
import hashlib
import json
import os
from pathlib import Path
from queue import Queue
import random
import subprocess
from threading import Thread

from compare_battle_sync import compare, read_trace


class Peer:
    def __init__(self, stack, fixture, game, profile, role, folder):
        self.stderr = stack.enter_context((folder / f"{role}.stderr.txt").open("w", encoding="utf-8"))
        self.trace = stack.enter_context((folder / f"{role}.jsonl").open("w", encoding="utf-8"))
        self.process = stack.enter_context(subprocess.Popen(
            [str(fixture), "--sync-trace", role, "delivery", profile],
            env=dict(os.environ, SHOGUN2_GAME_DIR=str(game)), stdin=subprocess.PIPE,
            stdout=subprocess.PIPE, stderr=self.stderr, text=True, encoding="ascii"))
        stack.callback(self.terminate)
        self.lines = Queue()
        Thread(target=self.read_stdout, daemon=True).start()
        self.trace_line()

    def terminate(self):
        if self.process.poll() is None:
            self.process.kill()
            self.process.wait(timeout=10)

    def read_stdout(self):
        for line in self.process.stdout:
            self.lines.put(line)
        self.lines.put(None)

    def read_line(self):
        line = self.lines.get(timeout=15)
        if line is None:
            raise RuntimeError(f"Fixture exited early ({self.process.poll()})")
        return line

    def trace_line(self):
        line = self.read_line()
        self.trace.write(line)
        return json.loads(line)

    def write(self, action, data):
        self.process.stdin.write(f"{action} {data}\n")
        self.process.stdin.flush()

    def pump(self):
        self.trace_line()
        self.trace_line()
        return self.trace_line()

    def emit(self, action, value):
        self.write(action, value)
        token, frame = self.read_line().split()
        if token != "wire":
            raise ValueError("Sender did not emit a native frame")
        return frame

    def finish(self):
        self.process.stdin.close()
        if self.trace_line()["phase"] != "complete" or self.process.wait(timeout=15):
            raise RuntimeError("Fixture did not complete")


def plans(seed):
    rng = random.Random(seed)
    cycle = [("possess", 0), ("send_move", 3000), ("send_halt", 0), ("release", 0), ("idle", 0)]
    yield "walk_stop", cycle
    yield "reverse_sprint", [("possess", 1), ("send_run", -4000), ("idle", 0),
                             ("send_move", 3000), ("send_halt", 0), ("release", 0), ("idle", 0)]
    yield "stop_on_release", [("possess", 0), ("send_move", 3000), ("send_full", 0),
                               ("send_halt", 0), ("release", 0), ("idle", 0)]
    yield "delayed_delivery", [("possess", 0), ("delay_move", 3000), ("idle", 0),
                                ("send_halt", 0), ("release", 0), ("idle", 0)]
    yield "unmoved_release", [("possess", 1), ("send_halt", 0), ("release", 0), ("idle", 0)]
    yield "no_delivery", [("possess", 0), ("drop_move", 3000), ("send_halt", 0), ("release", 0), ("idle", 0)]
    yield "one_delivery", [("possess", 0), ("one_move", 3000), ("send_halt", 0), ("release", 0), ("idle", 0)]
    repeat = []
    for i in range(6):
        repeat.extend([("waiting", rng.randrange(2)), ("registry", rng.randrange(2)), ("possess", i % 2),
                       (rng.choice(("send_run", "send_move")), rng.choice((-4500, -1200, 1300, 5100))),
                       ("idle", 0), ("send_run", rng.choice((-3000, 3500))), ("send_halt", 0),
                       ("send_halt", 0), ("release", 0), ("idle", 0)])
    yield "seeded_switch_and_release", repeat


def run_pair(args, folder, scenario, seed, role_order, plan):
    folder.mkdir()
    frames = []
    received_moves = 0
    actor_id = 0
    with ExitStack() as stack:
        peers = {role: Peer(stack, args.fixture, args.game, args.profile, role, folder) for role in role_order}

        def tick(action, payload, observer_payload=None):
            for role, peer in peers.items():
                data = payload if observer_payload is None or role == "owner" else observer_payload
                peer.write(action, data)
            return {role: peer.pump()["shared"] for role, peer in peers.items()}

        last = tick("idle", 0)
        for action, value in plan:
            synthetic = action in {"drop_move", "one_move", "delay_move"}
            if synthetic or action.startswith("send_"):
                before = last["owner"]
                actual = "send_move" if synthetic else action
                frame = peers["owner"].emit(actual, value)
                frames.append({"input": [action, value], "actor": actor_id, "frame": frame})
                if action == "delay_move":
                    last = tick("idle", 0)
                    if last["owner"] != before:
                        raise ValueError("Sender mutated shared state before delivery")
                owner_frame = "-" if action == "drop_move" else frame
                observer_frame = "-" if action in {"one_move", "drop_move"} else owner_frame
                last = tick("receive", owner_frame, observer_frame)
                if actual in {"send_move", "send_run"}:
                    if frame == "-":
                        raise ValueError("Moving owner did not produce a native packet")
                    other = 10 if actor_id == 9 else 9
                    for role, data in (("owner", owner_frame), ("observer", observer_frame)):
                        current = last[role]
                        if data == "-":
                            if current != before:
                                raise ValueError("Replica moved without receiving a native command")
                        else:
                            received_moves += 1
                            if current[f"order_{actor_id}"]["type"] != 1 or (
                                current[f"actor_{actor_id}"]["x_bits"] == before[f"actor_{actor_id}"]["x_bits"]
                            ):
                                raise ValueError("Native command failed to move its target")
                            if current[f"actor_{other}"]["x_bits"] != before[f"actor_{other}"]["x_bits"]:
                                raise ValueError("Actor packet moved the other member")
                elif actual == "send_halt" and frame != "-":
                    if any(current[f"order_{actor_id}"]["type"] != 2 or
                           current[f"order_{actor_id}"]["task_complete"] != 1 for current in last.values()):
                        raise ValueError("A peer failed to run the native halt task to completion")
            else:
                if action == "possess":
                    actor_id = 9 + value
                last = tick(action, value)
                if action == "release":
                    for state in last.values():
                        if state["formation_count"] != 2 or state[f"actor_{actor_id}"]["group"] != 1:
                            raise ValueError("Release lost original squad membership")
                    after = tick("idle", 0)
                    if any(after[role][f"actor_{actor_id}"]["x_bits"] != state[f"actor_{actor_id}"]["x_bits"]
                           for role, state in last.items()):
                        raise ValueError("Soldier continued on the player order after release")
                    last = after
        for peer in peers.values():
            peer.finish()
    traces = [read_trace((folder / f"{role}.jsonl").read_text(encoding="utf-8")) for role in role_order]
    result = compare(*traces)
    expected = "diverged" if scenario == "one_delivery" else "matched"
    result.update(case=scenario, seed=seed, roles=role_order, received_move_events=received_moves,
                  expected_result=result["outcome"] == expected)
    if any(row["local"]["lease_active"] for row in traces[role_order.index("observer")]):
        raise ValueError("Observer acquired a local possession lease")
    (folder / "wire.json").write_text(json.dumps(frames, indent=2) + "\n", encoding="utf-8")
    (folder / "comparison.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    if not result["expected_result"]:
        raise ValueError(f"{folder}: expected {expected}, got {result['outcome']}")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("fixture", "game", "output"):
        parser.add_argument(f"--{name}", required=True, type=Path)
    parser.add_argument("--profile", choices=("stock", "reviewed"), default="stock")
    parser.add_argument("--seed", type=int, default=156)
    parser.add_argument("--repeats", type=int, default=8)
    args = parser.parse_args()
    if not 1 <= args.repeats <= 32:
        parser.error("--repeats must be between 1 and 32")
    args.output.mkdir()
    runs = []
    for repeat in range(args.repeats):
        seed = args.seed + repeat
        order = ["owner", "observer"] if repeat % 2 == 0 else ["observer", "owner"]
        for name, plan in plans(seed):
            result = run_pair(args, args.output / f"{repeat:02d}-{name}", name, seed, order, plan)
            runs.append(result)
            print(f"{repeat:02d} {name} {result['outcome']}", flush=True)
    summary = {"profile": args.profile, "game_clients": 0,
               "fixture_sha256": hashlib.sha256(args.fixture.read_bytes()).hexdigest(),
               "engine_sha256": hashlib.sha256((args.game / "Empire.Retail.dll").read_bytes()).hexdigest(), "runs": runs}
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
