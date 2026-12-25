"""Run two independent owned-engine fixtures and compare their boundary traces."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import random
import subprocess


def read_trace(text):
    rows = []
    phases = ("input", "before_membership", "after_membership")
    for line in text.splitlines():
        row = json.loads(line)
        if not isinstance(row, dict) or row.keys() != {"tick", "phase", "ms", "input", "shared", "local"}:
            raise ValueError("Unexpected trace row schema")
        index = len(rows)
        if not index:
            expected = (0, "baseline")
        elif row["phase"] == "complete" and (index - 1) % len(phases) == 0:
            expected = ((index - 1) // len(phases), "complete")
        else:
            expected = ((index - 1) // len(phases) + 1, phases[(index - 1) % len(phases)])
        if (row["tick"], row["phase"]) != expected or (rows and rows[-1]["phase"] == "complete"):
            raise ValueError(f"Unexpected checkpoint at row {index + 1}")
        if not isinstance(row["shared"], dict) or not isinstance(row["local"], dict):
            raise ValueError("Expected shared and local state objects")
        if not isinstance(row["input"], list) or len(row["input"]) != 2:
            raise ValueError("Expected one input name and value per checkpoint")
        rows.append(row)
    return rows


def state_hash(state):
    return hashlib.sha256(json.dumps(state, sort_keys=True, separators=(",", ":")).encode()).hexdigest()


def different_fields(left, right, prefix=""):
    for key in sorted(left.keys() | right.keys()):
        name = f"{prefix}.{key}" if prefix else key
        if key not in left or key not in right:
            yield {"field": name, "present": [key in left, key in right],
                   "left": left.get(key), "right": right.get(key)}
        elif isinstance(left[key], dict) and isinstance(right[key], dict):
            yield from different_fields(left[key], right[key], name)
        elif left[key] != right[key]:
            yield {"field": name, "left": left[key], "right": right[key]}


def compare(left, right):
    first = None
    first_mutation = None
    input_mismatch = None
    for a, b in zip(left, right):
        boundary = ("tick", "phase", "input")
        if any(a[key] != b[key] for key in boundary):
            input_mismatch = {side: {key: row[key] for key in boundary}
                              for side, row in (("left", a), ("right", b))}
            break
        if first is None:
            hashes = [state_hash(row["shared"]) for row in (a, b)]
            if hashes[0] != hashes[1]:
                first = {key: a[key] for key in boundary}
                first["state_sha256"] = hashes
                first["differences"] = list(different_fields(a["shared"], b["shared"]))
        if first_mutation is None:
            # Readiness predicates can differ on the first call with a local
            # lease. Compare stored fields independently of those return values.
            stored = [{key: val for key, val in row["shared"].items()
                       if key not in {"native_arrived", "native_fire_wait"}} for row in (a, b)]
            differences = list(different_fields(*stored))
            if differences:
                first_mutation = {key: a[key] for key in boundary}
                first_mutation["state_sha256"] = [state_hash(state) for state in stored]
                first_mutation["differences"] = differences
    complete = [bool(t and t[-1]["phase"] == "complete") for t in (left, right)]
    if input_mismatch:
        outcome = "input_mismatch"
    elif not all(complete):
        outcome = "incomplete"
    elif first:
        outcome = "diverged"
    else:
        outcome = "matched"
    return {"outcome": outcome, "first_divergence": first, "first_stored_difference": first_mutation,
            "input_mismatch": input_mismatch,
            "complete": complete,
            "last_checkpoint": [[t[-1]["tick"], t[-1]["phase"]] if t else None for t in (left, right)]}


def run_peer(program, game, role, mode, profile, plan, timeout):
    env = dict(os.environ, SHOGUN2_GAME_DIR=str(game))
    try:
        run = subprocess.run([str(program), "--sync-trace", role, mode, profile], input=plan,
                             capture_output=True, timeout=timeout, env=env)
    except subprocess.TimeoutExpired as error:
        return "timeout", error.output or b"", error.stderr or b""
    status = f"exit:{run.returncode}" if run.returncode else "completed"
    return status, run.stdout, run.stderr


def read_peer(directory, label, result, inputs):
    status, trace, stderr = result
    (directory / f"{label}.jsonl").write_bytes(trace)
    (directory / f"{label}.stderr.txt").write_bytes(stderr)
    try:
        try:
            rows = read_trace(trace.decode())
        except ValueError:
            if status == "completed" or trace.endswith(b"\n"):
                raise
            rows = read_trace(trace.rsplit(b"\n", 1)[0].decode() if b"\n" in trace else "")
        if status == "completed":
            seen = [tuple(row["input"]) for row in rows if row["phase"] == "input"]
            if not rows or seen != inputs or rows[-1]["phase"] != "complete":
                raise ValueError("Completed fixture did not acknowledge the shared input plan")
        return status, rows
    except ValueError as error:
        return f"invalid trace: {error}", []


def run_pair(args, directory, inputs, roles, mode):
    directory.mkdir()
    plan = "".join(f"{action} {value}\n" for action, value in inputs).encode("ascii")
    (directory / "inputs.txt").write_bytes(plan)
    with ThreadPoolExecutor(2) as executor:
        futures = [executor.submit(run_peer, args.fixture, args.game, role, mode, args.engine_profile, plan, args.timeout)
                   for role in roles]
        left, right = [read_peer(directory, name, future.result(), inputs)
                       for name, future in zip(("left", "right"), futures)]
    result = compare(left[1], right[1])
    result["process_status"] = [left[0], right[0]]
    result["roles"] = roles
    result["battle_mode"] = mode
    if result["process_status"] != ["completed", "completed"]:
        result["outcome"] = "process_failure"
    (directory / "comparison.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    return result


def cases(seed, mode, swapped=False):
    rng = random.Random(seed)
    i = [("idle", 0)]
    enter = [("possess", 0), ("idle", 0), ("release", 0)]
    randomized = []
    for _ in range(8):
        randomized += [("place", rng.choice([0, 2000, 15000, 25000])),
                       ("possess", 0),
                       ("walk", rng.choice([2000, 4000, 15000, 22000])),
                       ("idle", 0), ("release", 0)]
    same = ("owner", "owner")
    split = ("observer", "owner") if swapped else ("owner", "observer")
    plans = {
        "idle": (i * 4, split, "named_control"),
        "enter_near_waiting": (i + [("waiting", 1), ("possess", 0), ("idle", 0)], split, "readiness"),
        "enter_near_idle": (i + [("waiting", 0), ("possess", 0), ("idle", 0)], split, "named_control"),
        "enter_separated": (i + [("place", 24000)] + enter, split, "diverge"),
        "enter_without_proximity": (i + [("registry", 0)] + enter, split, "diverge"),
        "local_walk": (i + [("waiting", 0), ("possess", 0), ("walk", 24000), ("release", 0)], split, "movement"),
        "actor_switch": (i + [("waiting", 0)] + enter + [("possess", 1), ("walk", 22000), ("release", 0)], same, "named_control"),
        "casualty": (i + [("waiting", 0), ("possess", 0), ("walk", 24000), ("casualty", 0), ("possess", 1),
                         ("release", 0)], same, "named_control"),
        "seeded": (i + [("waiting", 0)] + randomized, same, "named_control"),
    }
    if mode == "solo":
        return plans

    # Exercise the same reproductions in the guarded online branch. Keep an
    # actual owner-only native intent write as the missing-transport control.
    for name, (plan, _, expected) in plans.items():
        plans[name] = (plan, split, expected if name == "local_walk" else "named_control")
    network_seeded = []
    for _ in range(8):
        actor = rng.choice([0, 1])
        network_seeded += [
            ("waiting", rng.randrange(2)), ("registry", rng.randrange(2)),
            ("place", rng.choice([0, 8000, 24000])), ("possess", actor),
            (rng.choice(["native_insert", "native_transfer"]), actor),
            ("shared_step", rng.choice([-24000, 0, 4000, 25000])),
            ("shared_stop", 0), ("release", 0),
        ]
    plans["actor_switch"] = (i + enter + [("possess", 1), ("shared_step", 22000),
                                          ("release", 0)], split, "named_control")
    plans["casualty"] = (i + [("possess", 0), ("shared_step", 24000), ("casualty", 0),
                             ("possess", 1), ("release", 0)], split, "named_control")
    plans["seeded"] = (i + network_seeded, split, "named_control")
    plans["shared_move_stop_release"] = (
        i + [("possess", 0), ("shared_step", 24000), ("shared_step", -6000),
             ("shared_stop", 0), ("release", 0), ("idle", 0)], split, "named_control")
    plans["native_intent_local_only"] = (
        i + [("possess", 0), ("local_intent", 3000), ("release", 0)], split, "intent")
    return plans


def suite(args):
    args.output.mkdir()
    summary = []
    for repeat in range(args.repeats):
        for name, (plan, roles, expectation) in cases(args.seed + repeat, args.mode, repeat % 2).items():
            folder = args.output / f"{repeat:02d}-{name}"
            result = run_pair(args, folder, plan, roles, args.mode)
            first = result["first_divergence"]
            outcome = result["outcome"]
            mutation = result["first_stored_difference"]
            if expectation == "named_control":
                passed = outcome == "matched"
            elif expectation == "readiness":
                passed = (outcome == "diverged" and first["phase"] == "before_membership"
                          and first["input"][0] == "possess" and mutation is None)
            elif expectation in {"movement", "intent"}:
                action = "walk" if expectation == "movement" else "local_intent"
                field = "actor_0.x_bits" if expectation == "movement" else "actor_0.intent_x_bits"
                passed = (outcome == "diverged" and mutation is not None
                          and mutation["phase"] == "before_membership" and mutation["input"][0] == action
                          and any(change["field"] == field for change in mutation["differences"]))
            else:
                passed = (outcome == "diverged" and mutation is not None and
                          mutation["phase"] == "after_membership" and mutation["input"][0] == "possess")
            summary.append({"case": name, "seed": args.seed + repeat, "outcome": outcome,
                            "first_divergence": first, "first_stored_difference": mutation,
                            "expected_result": passed})
            print(folder.name, outcome, (first["tick"], first["phase"]) if first else "", flush=True)
    receipt = {"scope": "isolated owned-engine fixture", "runtime_game_clients": 0, "battle_mode": args.mode,
               "engine_profile": args.engine_profile,
               "fixture_sha256": hashlib.sha256(args.fixture.read_bytes()).hexdigest(),
               "engine_sha256": hashlib.sha256((args.game / "Empire.Retail.dll").read_bytes()).hexdigest(),
               "runs": summary}
    (args.output / "summary.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    return 0 if all(row["expected_result"] for row in summary) else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    offline = modes.add_parser("compare", help="Compare two existing JSONL traces")
    offline.add_argument("left", type=Path)
    offline.add_argument("right", type=Path)
    run = modes.add_parser("suite", help="Run the existing native proximity fixture in two processes")
    for flag in ("fixture", "game", "output"):
        run.add_argument(f"--{flag}", type=lambda value: Path(value).resolve(), required=True)
    run.add_argument("--mode", choices=("solo", "network"), default="network")
    run.add_argument("--engine-profile", choices=("stock", "reviewed"), default="stock")
    run.add_argument("--seed", type=int, default=156)
    run.add_argument("--repeats", type=int, choices=range(1, 33), default=3)
    run.add_argument("--timeout", type=float, default=20)
    args = parser.parse_args()
    if args.mode == "compare":
        traces = [read_trace(path.read_text(encoding="utf-8")) for path in (args.left, args.right)]
        result = compare(*traces)
        print(json.dumps(result, indent=2))
        return 0 if result["outcome"] == "matched" else 1
    if not args.fixture.is_file() or not (args.game / "Empire.Retail.dll").is_file():
        parser.error("Provide a compiled proximity fixture and an owned stock game directory")
    if not 0 < args.timeout <= 60:
        parser.error("Timeout must be between zero and 60 seconds")
    return suite(args)


if __name__ == "__main__":
    raise SystemExit(main())
