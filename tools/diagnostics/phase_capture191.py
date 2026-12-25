"""Turn adjudicated private traces into Capture.md CSV files, without guessing.

A diagnostic copy is a source of inputs and queue observations. It is never
a substitute for the two ordered simulation ledgers or the display witness.
See docs/testing/capture191.md for the companion files and study design.
"""
import argparse
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path

from phase_records191 import check, digest, paired, read, rows, token, uint
from read_phase191 import read_trace, ranks, summarize

ENGINES = {
    '022fae2e2da92b59b8b1b8ee52887003c624e3c8eca060b209f5d792a7f874f5',
    'c4d91d74ce9ff8338cf61d5b021b03a2776830177a590fcac205509a42239545'
}
PROFILE = ('engine', 'loader', 'adapter', 'payloads', 'scripts', 'map', 'rules',
           'seats', 'start', 'policy', 'protocol')
EVIDENCE = ('verified_visible', 'complete_inputs', 'complete_state', 'replay_matched',
            'no_game_oos', 'matched_gameplay', 'frame_pacing', 'pre_poll_timing')
RTS = {'MOVE': 'steer', 'HALT': 'brake', 'ATTACK_UNIT': 'engage'}
POSSESSION = {mount + '_' + kind: behavior for mount in ('FOOT', 'MOUNTED')
              for kind, behavior in (('TAP', 'steer'), ('SPRINT', 'sprint'),
                                     ('RELEASE', 'brake'), ('REVERSE', 'reverse'))}
CSV = {
    'attempts': 'seat serial kind input_qpc',
    'events': 'seat serial order_sha256 phase effect_qpc present_qpc frame_id behavior',
    'clock': 'seat phase local_qpc world result mode_ms marker_ms state_sha256 manifest_sha256 orders',
    'losses': 'seat serial ticket kind status reason',
}


def distribution(samples, hz, error):
    values = sorted(x for x in samples if x is not None)
    n = len(samples)
    def rank(p):
        i = (p*n+99)//100
        return values[i-1] if 1 <= i <= len(values) else None
    p95 = rank(95)
    result = {f'p{p}_ms': round(rank(p)*1000/hz, 6) if rank(p) is not None else None
              for p in (50, 95, 99)}
    return dict(result, n=n, missing=n-len(values), p95_rank=(95*n+99)//100, error_us=error,
                guarded=bool(p95 is not None and p95*1_000_000 + error*hz < 100_000*hz))


def proof(info, key):
    evidence = info['proof'][key]
    check(evidence == '' or token(evidence), 'invalid evidence ' + key)
    return bool(evidence)


def validate_study(info):
    check(info['schema'] == 'study191-1' and info['source'] in ('synthetic', 'paired_capture'),
          'study source')
    check(info['battle'] == 'land-1x' and info['clock'] in ('paired', 'native')
          and uint(info['host'], 0, 1) and uint(info['epoch'], 1, 2**64-1), 'battle')
    check(isinstance(info['condition'], str) and 0 < len(info['condition']) <= 128, 'condition')
    check(isinstance(info['peers'], list) and len(info['peers']) == 2, 'expected two peers')
    check(info['study'] in ('rts', 'possession'), 'study')
    profile = info['profile']
    check(profile['engine'] in ENGINES and all(token(profile[k]) for k in PROFILE), 'profile')
    check(profile['clock'] == info['clock'] and profile['mode'] == 'land-1x', 'profile mode')
    check(isinstance(info['exclusions'], list) and all(isinstance(v, str) and v
          for v in info['exclusions']), 'exclusion policy')
    check(profile['policy'] == digest(dict(study=info['study'], exclusions=info['exclusions'],
          condition=info['condition'], host=info['host'], semantics=info['semantics'])),
          'adjudication policy does not match the profile')
    for peer in info['peers']:
        check(peer['profile'] == digest(profile) and peer['engine'] == profile['engine'],
              'mixed configurations')
        check(uint(peer['frequency'], 1, 10**12) and uint(peer['error_us'], 0, 1_000_000)
              and uint(peer['ledger_count'], 1) and uint(peer['input_count'], 1),
              'clock or independent counts')
        check(token(peer['ledger_sha256']), 'ledger digest')
    return {key: proof(info, key) for key in EVIDENCE}


def same_entity(a, b):
    for key in ('entity', 'generation'):
        check(uint(a[key]) and uint(b[key]) and a[key] == b[key], 'wrong ' + key)


def velocity(v):
    check(isinstance(v, list) and len(v) == 2 and all(type(x) is int and abs(x) <= 2**48 for x in v),
          'use integer vectors in a fixed common scale')
    return v


def dot(a, b):
    return a[0]*b[0] + a[1]*b[1]


def attributed(ticket, effect, expected):
    check(effect['behavior'] == expected and token(effect['witness_sha256'])
          and token(effect['control_sha256']) and effect['authoritative'] is True
          and effect['first'] is True, 'missing authoritative observation')
    same_entity(ticket, effect)
    before, after = velocity(effect['before']), velocity(effect['after'])
    if expected == 'brake':
        check(dot(after, after) < dot(before, before), 'HALT requires actual braking')
    elif expected == 'engage':
        check(effect['target'] == ticket['target'] and uint(effect['target'])
              and uint(effect['target_generation'], ticket['target_generation'], ticket['target_generation'])
              and effect['pursuit_started'] is True, 'not pursuing the requested target')
    else:
        direction = velocity(ticket['direction'])
        old = dot(direction, before)
        new = dot(direction, after)
        check(new > max(0, old), 'no new steering in the requested direction')
        if expected == 'reverse':
            check(old < 0, 'no prior opposite movement')
        if expected == 'sprint':
            check(effect['sprinting'] is True and dot(after, after) > dot(before, before),
                  'no sprint acceleration')


def file_sha(path):
    with path.open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


class Side:
    def __init__(self, path, info, seat, kinds):
        self.folder = path / str(seat)
        self.seat = seat
        self.meta = info['peers'][seat]
        self.hz = self.meta['frequency']
        self.error = self.meta['error_us']
        self.kinds = kinds
        self.clock = []
        self.snapshots = []
        self.attempts = {}
        self.admitted = {}
        self.effects = {}
        self.frames = {}
        self.excluded = Counter()
        self.observer = None
        self.pre_poll = True
        self.ledger(info)

    def ledger(self, info):
        peer = self.meta
        if peer['origin'] == 'observer':
            path = self.folder / 'observer.bin'
            decoded = read_trace(path)
            h, ledger, _ = decoded
            check(not h['overruns'] and not h['faults'], 'damaged observer')
            check(h['engine'] == peer['engine'] and h['frequency'] == self.hz and
                  h['adapter'] == info['profile']['adapter'], 'foreign observer')
            check(h['source'] != 'synthetic' or info['source'] == 'synthetic', 'synthetic observer')
            check(info['clock'] == 'native', '191 cannot observe active half phases')
            self.observer = summarize(decoded)
            # Neither the OS delivery nor a sampled controller value by
            # itself verifies arrival before every relevant game poll.
            self.pre_poll = False
        else:
            check(peer['origin'] == 'independent', 'unknown ledger origin')
            path = self.folder / 'ledger.jsonl'
            ledger = rows(path)
        check(file_sha(path) == peer['ledger_sha256'], 'independent ledger changed')
        decisions = iter(rows(self.folder / 'classify.jsonl'))
        count = 0
        for count, raw in enumerate(ledger, 1):
            tag = next(decisions, None)
            check(tag is not None and uint(raw['ticket'], count, count) and
                  uint(tag['ticket'], count, count) and uint(raw['seat'], self.seat, self.seat)
                  and uint(raw['qpc'], 1), 'missing or repeated ledger ticket')
            check(type(tag['eligible']) is bool and token(tag['witness_sha256']), 'unreviewed input')
            if not tag['eligible']:
                check(tag['reason'] in info['exclusions'], 'unapproved exclusion')
                self.excluded[tag['reason']] += 1
                continue
            if self.observer is None:
                check(raw['source'] == 'pre_poll' and uint(raw['epoch'], info['epoch'], info['epoch']),
                      'unproven pre-poll or foreign session')
            else:
                check(raw['epoch'] == peer['observer_epoch'] and raw['cohort'] == peer['cohort'],
                      'foreign observer session')
            check(tag['kind'] in self.kinds and uint(tag['entity']) and uint(tag['generation'], 1),
                  'input class or generation')
            if tag['kind'] == 'ATTACK_UNIT':
                check(uint(tag['target']) and tag['target'] != tag['entity'] and
                      uint(tag['target_generation'], 1), 'invalid target')
            self.attempts[count] = dict(tag, qpc=raw['qpc'])
        check(count == peer['ledger_count'] and next(decisions, None) is None and
              len(self.attempts) == peer['input_count'], 'incomplete independent ledger')
        # Multiple producers can reserve after taking their QPC stamp.
        self.attempts = dict(sorted(self.attempts.items(), key=lambda p: (p[1]['qpc'], p[0])))
        for serial, entry in enumerate(self.attempts.values(), 1):
            entry['serial'] = serial

    def admit(self, item, p):
        ticket = item['ticket']
        check(ticket in self.attempts and ticket not in self.admitted, 'unknown or duplicate attempt')
        a = self.attempts[ticket]
        check(item['kind'] == a['kind'] and self.clock[0] <= a['qpc'] <= self.clock[p], 'wrong admission')
        same_entity(item, a)
        # Keep independent order evidence separate from the two simulation
        # manifests. Equal peers may execute the very same wrong order.
        check(a.get('expected_bcq_sha256') == hashlib.sha256(bytes.fromhex(item['records'])).hexdigest(),
              'authorized bytes differ from the independent order')
        auth = item['authority']
        check(uint(auth['seat'], self.seat, self.seat) and auth['verified'] is True
              and token(auth['evidence_sha256']), 'grant missing or revoked')
        if item['kind'] == 'ATTACK_UNIT':
            check(item['target'] == a['target'] and
                  uint(item['target_generation'], a['target_generation'], a['target_generation']),
                  'wrong order target')
        key = digest(item)
        self.admitted[ticket] = (p, key)
        return f"{self.seat}/{a['serial']}/{key}"

    def observe(self):
        for row in rows(self.folder / 'effects.jsonl'):
            k = row['ticket']
            check(uint(k, 1) and k in self.admitted and k not in self.effects, 'unmatched or repeated effect')
            sent, key = self.admitted[k]
            p, when = row['phase'], row['effect_qpc']
            a = self.attempts[k]
            check(row['order_sha256'] == key and uint(p, sent, len(self.clock)-1) and
                  uint(when, max(a['qpc'], self.clock[p-1]), self.clock[p]), 'order or effect time')
            check(row["state_at_close"] == self.snapshots[p], "effect state differs")
            attributed(a, row, self.kinds[a['kind']])
            self.effects[k] = row
        first_frame = prior = last = lost = 0
        durations = []
        for row in rows(self.folder / 'frames.jsonl'):
            frame, when = row['frame_id'], row['present_qpc']
            check(row['presented'] is True and uint(frame, last+1) and uint(when, prior+1)
                  and isinstance(row['visible'], list), 'invalid presentation')
            if last:
                lost += frame - last - 1
                durations.append(when - prior)
            else:
                first_frame = when
            prior, last = when, frame
            seen = set()
            for link in row['visible']:
                k = link['ticket']
                check(uint(k, 1) and k in self.effects and k not in seen, 'wrong frame ticket')
                seen.add(k)
                effect = self.effects[k]
                check(when >= effect['effect_qpc'] and link['order_sha256'] == effect['order_sha256']
                      and token(link['witness_sha256']) and link['observed'] == effect['behavior'],
                      'presentation link')
                same_entity(effect, link)
                if effect['behavior'] == 'engage':
                    check(link['target'] == effect['target'] and
                          uint(link['target_generation'], effect['target_generation'], effect['target_generation']),
                          'wrong visible target')
                self.frames.setdefault(k, (when, frame))
        self.frame_stats = dict(times_ms=ranks(durations, self.hz/1000), missing_ids=lost,
                                spans_run=bool(first_frame and first_frame <= self.clock[0]
                                               and prior >= self.clock[-1]))

    def timing(self, clock):
        hz = self.hz
        full = self.clock[::2] if clock == 'paired' else self.clock
        wall = full[-1] - full[0]
        sim = (len(full)-1) * 100
        gaps = [y-x for x, y in zip(full, full[1:])]
        slow = sum(g*20 > 3*hz for g in gaps)
        fast = sum(g*20 < hz for g in gaps)
        ok = sim >= 120000 and wall >= 120*hz and 995*wall <= sim*hz <= 1005*wall and not slow+fast
        return dict(seat=self.seat, sim_ms=sim, wall_ms=wall*1000/hz, ratio=sim*hz/(1000*wall),
                    full_gaps_ms=ranks(gaps, hz/1000), shortest_gap_ms=min(gaps)*1000/hz,
                    above150=slow, below50=fast, frames=self.frame_stats, clock_pass=ok)

    def collect(self, csv_rows):
        buckets = {k: [[], []] for k in self.kinds}
        losses = Counter()
        for k, a in self.attempts.items():
            serial, kind, stamp = a['serial'], a['kind'], a['qpc']
            check(self.clock[0] <= stamp <= self.clock[-1], 'input outside study interval')
            csv_rows['attempts'].append((self.seat, serial, kind, stamp))
            row = self.effects.get(k)
            when, frame = self.frames.get(k, (None, None))
            if row is not None:
                csv_rows['events'].append((self.seat, serial, row['order_sha256'], row['phase'],
                                           row['effect_qpc'], when, frame, row['behavior']))
            buckets[kind][0].append(None if row is None else row['effect_qpc'] - stamp)
            buckets[kind][1].append(None if when is None else when - stamp)
            if when is None:
                status = ('unadmitted' if k not in self.admitted else
                          'no_effect' if row is None else 'no_frame')
                reason = a.get('loss', 'unexplained')
                check(reason in {'unexplained', 'not_queued', 'acquisition', 'permission', 'path',
                                 'superseded', 'no_change', 'no_frame', 'cutoff', 'disconnect',
                                 'backpressure', 'transport', 'focus_loss'}, 'loss reason')
                csv_rows['losses'].append((self.seat, serial, k, kind, status, reason))
                losses[status + '/' + reason] += 1
        results = []
        for k, endpoints in buckets.items():
            a, b = [distribution(samples, self.hz, self.error) for samples in endpoints]
            results.append(dict(seat=self.seat, kind=k, behavior=self.kinds[k], effect=a,
                                visible=b, complete_screen=bool(a['n'] >= 200 and a['guarded']
                                and b['guarded'] and not a['missing'] and not b['missing'])))
        return results, losses


def evaluate(root):
    info = read(root/'run.json')
    flags = validate_study(info)
    kinds = RTS if info['study'] == 'rts' else POSSESSION
    sides = [Side(root, info, i, kinds) for i in (0, 1)]
    data = {k: [] for k in CSV}
    depths = [[], []]
    def visit(a, b, state, manifest):
        for side, record in zip(sides, (a, b)):
            side.clock.append(record['local_qpc'])
            side.snapshots.append(state)
            if 'queue_depth' in record:
                check(uint(record['queue_depth']), 'invalid queue depth')
                depths[side.seat].append(record['queue_depth'])
        p = a['phase']
        orders = '|'.join(sides[item['seat']].admit(item, p)
                          for item in a['manifest'] if item['ticket'])
        for row in (a, b):
            c = row['counters']
            data['clock'].append((row['seat'], p, row['local_qpc'], c['world'], c['result'],
                                  c['mode_ms'], c['marker_ms'], state, manifest, orders))
    comparison = paired(*(rows(s.folder/'steps.jsonl') for s in sides), visit=visit)
    check(comparison['outcome'] == 'matched_records', 'divergence ' + str(comparison['first_difference']))
    check(comparison['profile'] == digest(info['profile']) and comparison['clock'] == info['clock']
          and comparison['epoch'] == info['epoch'], 'foreign session')
    clocks, results, losses = [], [], []
    peers = []
    for side in sides:
        side.observe()
        clock = side.timing(info['clock'])
        clock['queue_depth'] = ranks(depths[side.seat])
        clocks.append(clock)
        samples, missing = side.collect(data)
        results.extend(samples)
        losses.append(dict(seat=side.seat, eligible=len(side.attempts), excluded=side.excluded,
                           loss=missing, observer=side.observer))
        peers.append({k: side.meta[k] for k in ('frequency', 'engine', 'profile', 'input_count', 'error_us')})
    flags['complete_state'] &= comparison['coverage'] == 'declared_complete'
    flags['pre_poll_timing'] &= all(s.pre_poll for s in sides)
    flags['frame_pacing'] &= all(c['frames']['spans_run'] and c['frames']['missing_ids'] == 0 for c in clocks)
    queue_audit = all(len(depths[s.seat]) == len(s.clock) for s in sides)
    numeric = all(r['complete_screen'] for r in results) and all(c['clock_pass'] for c in clocks)
    eligible = numeric and all(flags.values()) and queue_audit and info['source'] == 'paired_capture'
    paired_clock = info['clock'] == 'paired'
    schema = 1 if paired_clock and info['study'] == 'rts' else 'extension191-1'
    meta = dict(schema=schema, source=info['source'], battle='land-1x', clock=info['clock'],
                study=info['study'], host=info['host'], condition=info['condition'],
                period_us=50000 if paired_clock else 100000, phases=comparison['phases'], peers=peers,
                complete_state=flags['complete_state'] and flags['matched_gameplay'],
                replay_matched=flags['replay_matched'],
                verified_visible=flags['verified_visible'] and flags['frame_pacing'],
                complete_inputs=flags['complete_inputs'] and flags['pre_poll_timing'] and queue_audit,
                no_game_oos=flags['no_game_oos'])
    report = dict(study=info['study'], source=info['source'], condition=info['condition'],
                  host=info['host'], clock=clocks, comparison=comparison, groups=results, audit=losses,
                  evidence=flags, all_queue_depths_supplied=queue_audit, numeric_screen=numeric,
                  eligible_for_review=eligible, human_review_required=True, live_acceptance=False)
    return meta, data, report


def save(root, destination):
    meta, data, report = evaluate(root)
    destination.mkdir(parents=True, exist_ok=False)
    for name, value in [('capture', meta), ('screen', report)]:
        with (destination/(name+'.json')).open('x', encoding='utf8', newline='\n') as target:
            json.dump(value, target, indent=2, allow_nan=False)
            target.write('\n')
    for name, columns in CSV.items():
        with (destination/(name+'.csv')).open('x', encoding='utf8', newline='') as target:
            writer = csv.writer(target, lineterminator='\n')
            writer.writerow(columns.split())
            writer.writerows(data[name])
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('destination', type=Path, help='New output directory')
    args = parser.parse_args()
    try:
        report = save(args.root, args.destination)
    except (OSError, ValueError, KeyError, TypeError, RecursionError, AttributeError) as error:
        parser.error(str(error))
    print(json.dumps(report, indent=2, allow_nan=False))
    return 0 if report['eligible_for_review'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
