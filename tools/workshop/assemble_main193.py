"""Finish the regular land multiplayer pack from a matching combined Workshop build."""
from pathlib import Path
import argparse
import json
import struct
import subprocess
import sys

if not __debug__:
    raise RuntimeError("Run the package verifier with assertions enabled")

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description="Assemble the regular PC and Deck package from a fully verified combined build")
parser.add_argument("--build", required=True, type=Path, help="Parent of the completed workshop directory")
parser.add_argument("--luac", required=True, type=Path)
args = parser.parse_args()
out = args.build.resolve()
workshop = out / "workshop"
final = out / "package"
sys.path[:0] = [str(root / "tools"), str(root / "tools/deck")]
from game_packs import Pack, digest
from adapt_frontend181 import campaign_wrapper


def read(path):
    return json.loads(path.read_bytes())


def entries(path):
    raw = path.read_bytes()
    return {name: raw[at:at+size] for name, (at, size) in Pack(path).entries.items()}


release = read(root / "docs/current-release.json")
candidate = release["local_candidate"]
revision = candidate["revision"]
baseline = candidate["base_revision"]
assert release["branch"] == "main" and candidate["channel"] == "regular"
assert revision == 200 and baseline == 199 and candidate["previous_regular_revision"] == 199
assert candidate["land_multiplayer"] and not candidate["naval_possession"]
assert candidate["native_replay_revision"] == revision and candidate["native_replay_single_player_only"]
assert candidate["native_replay_eye_view"]
assert candidate["public_workshop_item"] == release["workshop"]["item"] == "3825625050"
assert not final.exists() and not (out / "verification.json").exists(), "Use a fresh regular output"
inputs = read(out / "components/build-inputs.json")
assert inputs["candidate"] == 181 and inputs["local_assets"] and inputs["source_files"]
assert all(digest(root / entry["path"]) == entry["sha256"] for entry in inputs["source_files"])
built = read(workshop / "verification.json")
assert all(digest(out / "components/bin" / key) == value for key, value in built["components"].items())
assert built["first_party_code_only"] and built["component_asset_audit"]["passed"]
checks = {x["name"] for x in built["fresh_checks"] if x["passed"]}
required = {"bridge-buffer", "bridge-hook", "bridge-trampoline", "bridge-hde32", "compile",
            "lua-bridge", "menu-failure-recovery", "enabled-ui-mod", "renamed-duplicate-bootstrap",
            "repeat-startup", "runtime-resources", "storage-lifetime", "mod-coexistence",
            "actual-qte-stock-startup", "actual-qte-occupied-live-hook", "actual-qte-independent-identity",
            "actual-qte-critical-engine-refusal"}
assert required <= checks and all(x["passed"] for x in built["fresh_checks"])
name = built["pack"]
assert name == "shogun2_unit_possession_workshop165.pack" and built["test"] == 181 and not built.get("quick_only")
pack = workshop / "package" / name
assert digest(pack) == built["pack_sha256"]
campaign = "ui/campaign ui/layout.root.luac"
front = "ui/frontend ui/layout_scripts/root.luac"
notes = "possession/PLAYING.md"
meta = "possession/workshop165.json"
new = entries(pack)
assert len(new) == 6 and campaign not in new
bridge = built["native_sha256"]
source = out / f"campaign{revision}.lua"
bytecode = out / f"campaign{revision}.luac"
source.write_text(campaign_wrapper(workshop / "source",bridge),encoding="utf-8")
luac = args.luac.resolve()
subprocess.run([str(luac), "-s", "-o", str(bytecode), str(source)], check=True)
new[campaign] = bytecode.read_bytes()
assert new[campaign][:12] == bytes.fromhex("1b4c75615100010404040400")
assert all(bridge.encode() in new[key] for key in (campaign, front))
new[notes] = (root / "README.md").read_bytes()
assert new[notes] and f"Regular {revision}".encode() in new[notes]
metadata = json.loads(new[meta])
assert name == candidate["pack"]
capabilities = dict(land_multiplayer=True, naval_possession=False, native_replay_land_only=True,
                    phase_runtime="native command batches only", phase_diagnostics_default=False)
metadata.update(**capabilities, local_candidate=f"main{revision}", public_revision=f"main{revision}",
                release_channel="regular", public_workshop_item=candidate["public_workshop_item"],
                public_version=release["version"], diagnostic_runtime_source_digest=inputs["source_digest"],
                solo_attack_qte=True, solo_defense_qte=True,
                native_replay_revision=revision, native_replay_format=3, native_replay_legacy_read=2,
                native_replay_single_player_only=True, native_replay_eye_view=True, native_replay_live_verified=False,
                online_personal_combat="matched-peer lockstep trial", gameplay_baseline=baseline, live_gameplay_verified=False)
assert metadata["native_sha256"] == bridge and metadata["gameplay_components"] == built["components"]
assert metadata["local_candidate"] == "main200" and not metadata.get("testing_local_handoff")
new[meta] = (json.dumps(metadata, indent=2) + "\n").encode("utf-8")
assert len(new) == 7
index = b"".join(struct.pack("<I", len(data)) + key.replace("/", "\\").encode() + b"\0" for key, data in new.items())
stamp, = struct.unpack_from("<Q", pack.read_bytes(), 24)
target = final / name
final.mkdir()
with target.open("xb") as package:
    package.write(struct.pack("<4s5IQ", b"PFH3", 3, 0, 0, len(new), len(index), stamp) +
                  index + b"".join(new.values()))
assert entries(target) == new
receipt = dict(**capabilities, candidate=181, revision=revision, base_revision=baseline, channel="regular", pack=name,
               pack_sha256=digest(target), pack_bytes=target.stat().st_size, native_sha256=bridge,
               component_sha256=built["components"], public_workshop_item=candidate["public_workshop_item"],
               native_replay_revision=revision, native_replay_format=3, native_replay_single_player_only=True,
               native_replay_eye_view=True, native_replay_live_verified=False,
               offline_base_pack_checks=len(checks), staged=False, uploaded=False, live_gameplay_verified=False)
(out / "verification.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
print(json.dumps(receipt, indent=2), flush=True)
