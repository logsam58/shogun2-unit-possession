"""Offline cross-check of rts-single captures against the supplied phase lab.

Uses only the synthetic one-unit replacement subset. Verifies the x86
process pair's exact BCQs, selected state and digest chain independently,
then projects those commands onto the laboratory's instruction slices.
Never feed a live packet to this tool. Only a fresh, trusted copy of the
user's *offline* phase lab is supported. See docs/testing/revision191.md.
"""
import argparse
from collections import Counter
import csv
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

from phase_capture191 import ENGINES, RTS, distribution, file_sha
from phase_records191 import bcq, check, paired, rows, token, unique

LAB = 'ea0056408eb5eb0373ae0dffeff80ffd94ce305cb40c464750d286be3d81e0ad'


def lab_modules(source):
    base = source.resolve()
    sums = base / 'SHA256SUMS'
    check(file_sha(sums) == LAB, 'unsupported phase kit')
    paths = {}
    for text in sums.read_text(encoding='utf-8').splitlines():
        value, name = text.split('  ', 1)
        if name.endswith('.py'):
            p = (base / name).resolve()
            check(p.is_relative_to(base) and file_sha(p) == value, 'changed kit source ' + name)
            paths[p] = value
    for directory in (base, base / 'engine'):
        for p in directory.iterdir():
            if p.suffix.lower() in ('.py', '.pyd', '.pyc'):
                check(p.resolve() in paths, 'unexpected local Python module')
    sys.path.extend([str(base), str(base / 'engine')])
    from battle_phases import order, QUERIES, F, TARGET, DI
    from records import RecordBox
    from observe import causal
    from counterfactual import Undo
    from grid_plane import GridArena
    import unicorn
    check(unicorn.__version__ == '2.1.4', 'wrong emulator')
    for name in ('battle_phases', 'records', 'observe', 'counterfactual', 'grid_plane'):
        check(Path(sys.modules[name].__file__).resolve() in paths, 'unverified lab module ' + name)

    class OrderedArena(GridArena):
        # The fold profile already admits in order before a normal step.
        # Check consecutive serials even within a single seat's batch.
        omit = None

        def apply(self, phase, items):
            self.starting = {}
            self.pursuit_witness = {}
            result = super().apply(phase, items)
            result['pursuit'] = dict(self.pursuit_witness)
            return result

        def watch(self, cpu, address, size, data):
            super().watch(cpu, address, size, data)
            if self.profile != 'fold' or address not in (0x1016d9ed, 0x1016da39):
                return
            # Query identity, squad ownership, actual attack parent and
            # target must all agree. The ready branch alone isn't a move.
            child = self.reg(DI)
            query = self.read(child + 0x30)
            i = QUERIES.index(query)
            cmd = self.actions[i]
            # +8 is the stack root. A preceding MOVE may still occupy
            # that position. Follow the actual stack to the direct parent.
            depth = self.read(F[i]+0x460)
            check(2 <= depth <= 8, 'controller depth')
            chain = [self.read(F[i]+0x420+8*j) for j in range(depth)]
            pos = chain.index(child)
            check(pos > 0 and chain.count(child) == 1 and self.read(child+8) == chain[0],
                  'controller ancestry')
            parent = chain[pos-1]
            check(self.read(child+0x24) == parent+0x64
                  and self.read(parent) == 0x115c0dfc and self.read(child) == 0x115c0a48
                  and self.read(parent+0x24) == TARGET[i] and self.requests[i] == self.targets[i]
                  and self.read(query+0x14) == 3 and self.get(query+0x18, 1)[0] == 1, 'pursuit target')
            if address == 0x1016d9ed:
                check(not self.get(child+0x34, 1)[0] and i not in self.starting, 'repeated start')
                self.starting[i] = child
            else:
                check(self.starting.get(i) == child and self.get(child+0x34, 1)[0] == 1
                      and i not in self.pursuit_witness, 'unmatched pursuit')
                if cmd and cmd.kind == 'ATTACK_UNIT' and cmd.target == i+101:
                    self.pursuit_witness[i] = cmd.serial

        def setup_checks(self, items):
            seats = [c.seat for c in items]
            check(seats == sorted(seats) and max(Counter(seats).values(), default=0) <= 32,
                  'noncanonical or overfull phase')
            super().setup_checks([])
            for command in items:
                super().setup_checks([command])

        def admit(self, cmd):
            if cmd != self.omit:
                super().admit(cmd)
    return OrderedArena, Undo, causal, RecordBox, order


def u32(*values):
    return struct.pack('<'+'I'*len(values), *values)


def sha(b):
    return hashlib.sha256(b).digest()


def read_stream(path, engine):
    meta = json.loads((path/'summary.json').read_bytes(), object_pairs_hook=unique)
    check(meta['fixture'] == 'Testing 191 process pair' and meta['live_acceptance'] is False and
          meta['mode'] == 'rts-single' and meta['source'] == 'synthetic' and meta['engine'] == engine and
          meta['clock'] == 'virtual' and token(meta['executable']), 'unsupported trial')
    peers = [list(rows(path/f'peer{i}.jsonl')) for i in (0, 1)]
    audit = paired(*peers)
    check(audit['outcome'] == 'matched_records' and audit == meta['comparison'] and
          audit['clock'] == 'paired' and audit['coverage'] == 'subset' and audit['epoch'] == 387,
          'unmatched trials')
    attempts = {}
    times = []
    for i, log in enumerate(peers):
        clock = [r['local_qpc'] for r in log]
        times.append(clock)
        with (path/f'attempts{i}.csv').open(encoding='utf-8', newline='') as f:
            for j, row in enumerate(csv.DictReader(f), 1):
                p = int(row['phase'])
                at = p + p % 2
                t = int(row['stimulus_us'])
                check(i == int(row['seat']) and int(row['serial']) == j and row['kind'] in RTS
                      and 1 <= p < len(log) and int(row['applied_phase']) == at and
                      0 <= t <= int(row['available_us']) <= int(row['close_us']) <= clock[p]
                      and clock[at] == int(row['applied_us']) and int(row['witness']) == 3, 'observation')
                attempts[i, j] = dict(seat=i, serial=j, kind=row['kind'], received=p,
                                      world=at, raw_us=t, effect=None, reason='no_distinct_motion')
    check(len(attempts) == audit['transactions'], 'incomplete ledger')
    verify_receipts(peers[0], attempts)
    return peers[0], attempts, times, meta


def verify_receipts(log, attempts):
    """Independently reconstruct both complete S2C2 envelopes and the x86 state."""
    prev = bytes.fromhex(log[0]['state']['selected_sha256'])
    check(log[0]['state']['receipt_chain'] == prev.hex(), 'first state')
    count = 0
    waiting = []
    for r in log[1:]:
        p, batch = r['phase'], r['manifest']
        check([x['seat'] for x in batch] == sorted(x['seat'] for x in batch), 'order')
        ballot = bytearray(b'S2M2')
        for i in (0, 1):
            current = [x for x in batch if x['seat'] == i]
            check(len(current) <= 32, 'size')
            block = bytearray(b'S2C2'+u32(19101, r['epoch'], 0, p, i)
                              + bytes.fromhex(r['profile']) + prev + u32(len(current)))
            for x in current:
                seq = x['ordinal']
                attempt = attempts[i, seq]
                check(x['ticket'] == seq and x['entity'] == i+1 and x['generation'] == 1
                      and x['authority'] == dict(fixture=True, holder=i, units=[i+1], append=False)
                      and x['target'] == (101+i if x['kind'] == 'ATTACK_UNIT' else 0)
                      and x['kind'] == attempt['kind'] and p == attempt['received'], 'grant or identity')
                frame = bcq(x['records'])
                data = u32(seq, len(frame)) + frame
                block.extend(data)
                waiting.append(u32(p, i) + data)
            ballot.extend(u32(len(block)) + block)
        state = bytearray()
        if not p % 2:
            for _ in waiting:
                count += 1
                state.extend(u32(count))
            waiting.clear()
        state.extend(u32(p//2, p, len(waiting))+b''.join(waiting))
        selected = sha(state)
        prev = sha(b'S2H2' + sha(ballot) + selected)
        check(r['state'] == dict(receipt_chain=prev.hex(), selected_sha256=selected.hex()),
              f'wrong selected state or receipt at {p}')
    check(not waiting and count == len(attempts), 'undrained')


def reconstruct(log, reader, order):
    commands = [[]]
    for r in log[1:]:
        group = []
        for x in r['manifest']:
            c = order(x['seat'], x['ordinal'], x['kind'])
            # Compare with *newly encoded* VM bytes before passing the record
            # to the bounded VM reader. No emulation of arbitrary command data.
            payload = bytes.fromhex(x['records'])
            check(reader.encode(c) == payload, 'x86 versus emulated writer')
            check(reader.check(c, payload) == c, 'emulated BCQ decode')
            group.append(c)
        commands.append(group)
    return commands


def effects(data, modules, seq, attempts, times):
    Arena, Undo, causal, _, _ = modules
    ref, twin, control = [Arena(data, profile='fold') for _ in range(3)]
    stats, checks = Counter(), Counter()
    recorded = [None]
    # First pass records the actual fold policy. No admission or motion on
    # odd phases. The ordinary full world decides when the actor will turn.
    for p, group in enumerate(seq[1:], 1):
        initial = ref.state()
        state = ref.apply(p, group)
        if p % 2:
            check(initial == state['state'] and not state['admitted'], 'midpoint changed the world')
        else:
            ordered = seq[p-1] + group
            check([t[:3] for t in state['admitted']] == [(c.seat, c.serial, c.kind) for c in ordered],
                  'native order altered')
            for i, cmd in enumerate(ref.actions):
                if cmd and causal(ref, cmd, initial[i], state['state'][i]):
                    checks[p, i, cmd.serial] += 1
        recorded.append(state)
    digest = hashlib.sha256()
    for p, group in enumerate(seq[1:], 1):
        whole = seq[p-1] + group if p % 2 == 0 else []
        backup = Undo(twin) if whole else None
        actual = twin.apply(p, group)
        check(actual == recorded[p], f'first emulated replay difference at {p}')
        if not whole:
            continue
        for n, cmd in enumerate(whole):
            i = cmd.seat
            row = attempts[i, cmd.serial]
            backup.restore(control)
            control.omit = cmd
            until = p
            # Stop at the next replacement. Dropping an earlier command
            # changes no later order's identity, tick or time of availability.
            superseded = any(c.seat == i for c in whole[n+1:])
            for j in range(p, len(seq)):
                if j > p and j % 2 == 0 and any(c.seat == i for c in seq[j-1]+seq[j]):
                    break
                shadow = control.apply(j, seq[j])
                compared = recorded[j]
                check(shadow['clock'][:4] == compared['clock'][:4], 'omission changed time')
                if j == p:
                    digest.update(bytes.fromhex(shadow['chain']))
                    stats['omissions'] += 1
                if j % 2:
                    continue
                until = j
                a, b = compared['state'][i], shadow['state'][i]
                other, alt = compared['state'][1-i], shadow['state'][1-i]
                check(all(other[k] == alt[k] for k in ('p', 'v')), 'unrelated movement')
                dp, dv = math.dist(a['p'], b['p']), math.dist(a['v'], b['v'])
                if superseded:
                    row['reason'] = 'superseded_same_world'
                    break
                if (cmd.kind == 'ATTACK_UNIT' and compared['pursuit'].get(i) == cmd.serial
                        and i not in shadow['pursuit'] and control.requests[i] != control.targets[i]
                        and 'pursuit_us' not in row):
                    row.update(pursuit_phase=j, pursuit_us=times[i][j]-row['raw_us'])
                if (checks[j, i, cmd.serial] and dp > 1e-6 and dv > .02 and
                        (cmd.kind != 'HALT' or b['speed'] > a['speed'] + .02)):
                    row.update(reason='attributable', effect=j, change_us=times[i][j]-row['raw_us'])
                    break
            row['last_check'] = until
            stats[row['reason']] += 1
    check(stats['omissions'] == len(attempts), 'incomplete comparisons')
    # Alternative policies are counterfactual only. The supplied startup
    # routines are not defined for two replacements for one actor at one cutoff.
    compare = {}
    if all(len({c.seat for c in g}) == len(g) for g in seq):
        for mode in ('stage', 'split'):
            world = Arena(data, profile=mode)
            differences = Counter()
            for p, group in enumerate(seq[1:], 1):
                out = world.apply(p, group)
                base = recorded[p]
                check(out['clock'][:4] == base['clock'][:4], 'alternative clock')
                for i in (0, 1):
                    a, b = out['state'][i], base['state'][i]
                    different = a['p'] != b['p'] or a['v'] != b['v']
                    if different:
                        differences['odd' if p % 2 else 'even'] += 1
                        differences.setdefault('first_phase', p)
            compare[mode] = dict(comparisons_per_parity=len(seq)-1, count=dict(differences),
                                 terminal=out['chain'])
    else:
        compare['excluded'] = 'multiple orders from one seat in one phase'
    return dict(controls=compare, counts=dict(stats), omitted_sha256=digest.hexdigest(),
                terminal=recorded[-1]['chain'], doubled_replay=True, phases=len(seq)-1)


def run(args):
    data = args.image.read_bytes()
    engine = hashlib.sha256(data).hexdigest()
    check(engine in ENGINES, 'unsupported image')
    log, attempts, times, meta = read_stream(args.trial, engine)
    modules = lab_modules(args.lab)
    seq = reconstruct(log, modules[3](data), modules[4])
    result = effects(data, modules, seq, attempts, times)
    groups = []
    for i in (0, 1):
        for kind in RTS:
            cases = [r for r in attempts.values() if r['seat'] == i and r['kind'] == kind]
            result_field = 'pursuit_us' if kind == 'ATTACK_UNIT' else 'change_us'
            groups.append(dict(seat=i, kind=kind, reasons=dict(Counter(r['reason'] for r in cases)),
                               behavior=RTS[kind],
                               behavior_ms=distribution([r.get(result_field) for r in cases], 1000000, 0),
                               modeled_ms=distribution([r.get('change_us') for r in cases], 1000000, 0),
                               presentation_ms=distribution([None]*len(cases), 1000000, 0)))
    result.update(engine=engine, executable=meta['executable'], profile=meta['comparison']['profile'],
                  compared=meta['comparison'], groups=groups, kit=LAB, live_acceptance=False,
                  basis='Virtual full boundaries only. No emulation cost or presented frame measured.')
    args.out.mkdir(parents=True, exist_ok=False)
    with (args.out/'cases.csv').open('x', encoding='utf-8', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=sorted(set().union(*attempts.values())), lineterminator='\n')
        writer.writeheader()
        writer.writerows(attempts.values())
    (args.out/'summary.json').write_text(json.dumps(result, indent=2, allow_nan=False)+'\n', encoding='utf-8')
    print('Matched fixture replay on both passes.', result['counts'])
    for g in groups:
        print(g['seat'], g['kind'], g['behavior_ms']['p95_ms'], g['modeled_ms']['p95_ms'], g['reasons'])


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('lab', type=Path, help='Extracted phase kit, unmodified')
    ap.add_argument('image', type=Path, help='Preserved engine file')
    ap.add_argument('trial', type=Path, help='run_phase191 --mode rts-single --clock virtual')
    ap.add_argument('out', type=Path, help='Fresh output directory')
    run(ap.parse_args())
