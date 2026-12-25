"""Write a synthetic study to exercise the exporter. No clocks or engine."""
import argparse
import hashlib
import json
from pathlib import Path

from phase_capture191 import ENGINES, PROFILE, EVIDENCE, RTS, POSSESSION, file_sha
from phase_records191 import DOMAINS, canonical, check, digest


def write(path, items):
    with path.open('xb') as f:
        for item in items:
            f.write(canonical(item) + b'\n')


def make(out, study='rts', clock='paired', n=201, short=False):
    check(0 < n <= 250 and (not short or n < 3), 'fixture size')
    kinds = RTS if study == 'rts' else POSSESSION
    unit = 50 if clock == 'paired' else 100
    count = len(kinds)*n
    end = 2*(count+1) if short else max(120200//unit, 2*(count+1))
    condition = 'generated schema test'
    policy = dict(study=study, exclusions=['non_order'], condition=condition, host=1,
                  semantics='synthetic integer vectors')
    profile = {k: digest(['test', k]) for k in PROFILE}
    profile.update(engine=sorted(ENGINES)[0], clock=clock, mode='land-1x', policy=digest(policy))
    info = dict(schema='study191-1', source='synthetic', clock=clock, battle='land-1x', epoch=41,
                profile=profile, peers=[], proof={k: digest(['demo', k]) for k in EVIDENCE}, **policy)
    tag = digest(profile)
    steps = {}
    out.mkdir(parents=True, exist_ok=False)
    for i in range(2):
        folder = out/str(i)
        folder.mkdir()
        hz = (1_000_000, 3_500_000)[i]
        origin = (10, 9_000_000_000)[i]
        def at(ms):
            return origin + ms*(hz//1000)
        ledger, decisions, effects, visible = [], [], [], {}
        for j in range(count):
            kind = list(kinds)[j % len(kinds)]
            behavior = kinds[kind]
            ticket = j+1
            phase = 1 + (j*(end-2))//count
            start = (phase-1)*unit
            proof = digest(['test', i, ticket])
            target = 33 + i
            key = dict(ticket=ticket, entity=i, generation=7)
            item = dict(key, seat=i, ordinal=ticket, kind=kind, records='07005445535400',
                        authority=dict(seat=i, verified=True, evidence_sha256=proof))
            if behavior == 'engage':
                item.update(target=target, target_generation=19)
            steps.setdefault(phase, []).append(item)
            ledger.append(dict(ticket=ticket, seat=i, qpc=at(start+1), source='pre_poll', epoch=41))
            decisions.append(dict(key, eligible=True, kind=kind, target=target, direction=[0, 1],
                                  target_generation=19, witness_sha256=proof,
                                  expected_bcq_sha256=hashlib.sha256(bytes.fromhex(item['records'])).hexdigest()))
            link = dict(key, order_sha256=digest(item), target=target, target_generation=19, witness_sha256=proof)
            before = [0, {'brake': 10, 'reverse': -8}.get(behavior, 0)]
            world = phase//2 if clock == 'paired' else phase
            effects.append(dict(link, first=True, authoritative=True, control_sha256=proof,
                                state_at_close=digest({k: [world] for k in DOMAINS}),
                                behavior=behavior, effect_qpc=at(start+25), phase=phase,
                                before=before, after=[0, 5], sprinting=True, pursuit_started=True))
            visible[start+40] = [dict(link, observed=behavior)]
        ledger.append(dict(ticket=count+1, seat=i, qpc=at(end*unit), source='pre_poll', epoch=41))
        decisions.append(dict(ticket=count+1, eligible=False, reason='non_order', witness_sha256=tag))
        write(folder/'ledger.jsonl', ledger)
        write(folder/'classify.jsonl', decisions)
        write(folder/'effects.jsonl', effects)
        write(folder/'frames.jsonl', (
            dict(frame_id=1+ms//10, present_qpc=at(ms), presented=True, visible=visible.get(ms, []))
            for ms in range(0, end*unit+1, 10)))
        info['peers'].append(dict(engine=profile['engine'], profile=tag, frequency=hz, error_us=1000,
                                  ledger_count=count+1, input_count=count, origin='independent',
                                  ledger_sha256=file_sha(folder/'ledger.jsonl')))
    for i, peer in enumerate(info['peers']):
        def stream():
            for p in range(end+1):
                world = p//2 if clock == 'paired' else p
                state = {k: [world] for k in DOMAINS}
                yield dict(seat=i, phase=p, epoch=41, profile=tag, clock=clock, coverage='declared_complete',
                           local_qpc=(10, 9_000_000_000)[i] + p*unit*(peer['frequency']//1000),
                           queue_depth=0, state=state, manifest=steps.get(p, []),
                           counters=dict(world=world, result=world, mode_ms=100*world, marker_ms=100*world))
        write(out/str(i)/'steps.jsonl', stream())
    (out/'run.json').write_text(json.dumps(info, indent=2)+'\n', encoding='utf8')


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('out', type=Path)
    ap.add_argument('--clock', choices=('native', 'paired'), default='paired')
    ap.add_argument('--study', choices=('rts', 'possession'), default='rts')
    args = ap.parse_args()
    make(args.out, args.study, args.clock)
