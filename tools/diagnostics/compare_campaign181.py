"""Compare two local Testing 181 handoffs at matched battle ticks.

Reads files only. The two clients must have recorded the same battle. Matching
samples provide bounded evidence, never a claim about an entire Steam session.
"""
import argparse
import json
from pathlib import Path

AGREEMENT = 9
PARTICIPANT = 10
FIELDS = ("slot", "actor", "unit", "lease", "mounted", "mount", "x_bits",
          "z_bits", "fatigue", "reload_bits", "shot_serial", "melee_link")


def read(path):
    data = Path(path).read_bytes()
    if len(data) > 1024 * 1024:
        raise ValueError("Expected a bounded Codex-handoff.json")
    return json.loads(data.decode("utf-8-sig"))


def index(report):
    if not isinstance(report, dict) or report.get("format") != "shogun2-testing-codex-handoff" or report.get("schema") != 2:
        raise ValueError("Use a Testing handoff with schema 2")
    rows = report.get("events")
    if not isinstance(rows, list) or len(rows) > 512:
        raise ValueError("Invalid event list")
    inputs, states, times = {}, {}, {}
    for row in rows:
        if not isinstance(row, list) or len(row) != 17 or any(type(x) is not int or not 0 <= x <= 0xffffffff for x in row):
            raise ValueError("Invalid event fields")
        channel, sequence, tick, kind, network, *v = row
        if channel or not network:
            continue
        if kind == AGREEMENT:
            mask, offers, confirmed, build, cohort = v[:5]
            if mask > 255 or confirmed & ~mask or offers & ~mask:
                raise ValueError("Invalid seat masks")
            if not (mask & (mask - 1)) or mask != offers or mask != confirmed or not cohort or not build:
                continue
            key = (tick, cohort)
            times[tick] = key
            inputs[key] = tuple(v)
        if kind == PARTICIPANT and tick in times:
            if v[0] >= 8 or not v[2] or not v[3] or v[4] > 1:
                raise ValueError("Invalid participant")
            key = times[tick]
            if not inputs[key][5] & (1 << v[0]):
                raise ValueError("Participant without an active lease")
            states[key, v[0]] = tuple(v)
    return inputs, states


def compare(first, second):
    a, b = index(first), index(second)
    result = {"outcome": "no_shared_ticks", "paired_ticks_compared": 0,
              "soldier_samples_compared": 0, "missing_soldier_samples": 0,
              "first_difference": None,
              "capture_drops": [int(r.get("ring_contention", 0)) + int(r.get("ring_overwrites", 0))
                                for r in (first, second)]}
    identity = ("game_pid", "game_start_filetime")
    if all(first.get(k) and first.get(k) == second.get(k) for k in identity):
        result["outcome"] = "same_process"
        return result
    for key in ("engine_disk_sha256", "loaded_adapter_backing_sha256"):
        if first.get(key) != second.get(key):
            result.update(outcome="different_builds", first_difference={"field": key})
            return result
    if not a[0] or not b[0]:
        reports = [r.get("shared_commands") or {} for r in (first, second)]
        result["outcome"] = ("different_builds" if any(r.get("incompatible") for r in reports)
                             else "no_confirmed_pair")
        return result
    for key in sorted(a[0].keys() & b[0].keys()):
        tick, _ = key
        x, y = a[0][key], b[0][key]
        result["paired_ticks_compared"] += 1
        for field, i in (("build", 3), ("slots", 0), ("admitted", 7), ("input_digest", 11),
                         ("possessing", 5)):
            if x[i] != y[i]:
                result.update(outcome="input_difference" if i != 5 else "soldier_difference",
                              first_difference={"tick": tick, "field": field, "values": [x[i], y[i]]})
                return result
        for slot in range(8):
            if not (x[5] & (1 << slot)):
                continue
            left, right = a[1].get((key, slot)), b[1].get((key, slot))
            if left is None or right is None:
                result["missing_soldier_samples"] += 1
                continue
            result["soldier_samples_compared"] += 1
            for name, one, two in zip(FIELDS, left, right):
                if one != two:
                    result.update(outcome="soldier_difference",
                                  first_difference={"tick": tick, "slot": slot, "field": name,
                                                    "values": [one, two]})
                    return result
    if result["paired_ticks_compared"]:
        result["outcome"] = "inputs_only"
        if result["soldier_samples_compared"]:
            result["outcome"] = "matched_samples"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=Path)
    parser.add_argument("second", type=Path)
    parser.add_argument("--phases", action="store_true",
                        help="Compare phase JSONL in seat order, including full manifests and typed state")
    args = parser.parse_args()
    try:
        if args.phases:
            import phase_records191 as phases
            result = phases.paired(phases.rows(args.first), phases.rows(args.second))
        else:
            result = compare(read(args.first), read(args.second))
    except (ValueError, OSError, TypeError, AttributeError, KeyError, RecursionError) as error:
        parser.error(str(error))
    print(json.dumps(result, indent=2))
    return 0 if result["outcome"] in ("matched_samples", "matched_records") else 1


if __name__ == "__main__":
    raise SystemExit(main())
