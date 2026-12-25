"""Run two isolated verify_phase_control191 fixtures through local pipes.

Models two delivery legs for the proposal and the manifest vote. No Steam,
network connection, user input, graphics or live Shogun process. Clock values
are either a deterministic schedule or per-process QPC, never both pooled.
"""
import argparse
import bisect
from collections import Counter
import csv
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import time

from phase_capture191 import ENGINES, RTS, distribution, file_sha
from phase_records191 import canonical, check, paired, rows, token
from read_phase191 import ranks

NAMES = tuple(RTS)
ORDERS = ('TAP', 'IDLE', 'SPRINT', 'HOLD', 'HOLD', 'REVERSE', 'HOLD', 'BRAKE_RELEASE',
          'HOLD', 'HOLD', 'RELEASE', 'IDLE', 'IDLE', 'HOLD', 'HOLD', 'SUSTAINED_REVERSE',
          'HOLD', 'HOLD', 'HOLD', 'IDLE')
MODES = ('rts', 'foot', 'mounted', 'rts-single')
ARMY = ('rts', 'rts-single')
METRICS = ('enqueued', 'high_water', 'high_water_bytes', 'blocked', 'carry', 'empty', 'late', 'commits')


def kind_of(mode, reverse, i, index):
    if mode in ARMY:
        return NAMES[(index-1 + (2 if i ^ reverse else 0)) % 3]
    return mode.upper() + '_' + ORDERS[(index-1) % len(ORDERS)]


def planned(args, i):
    role = int(args.reverse) ^ i
    result = []
    if args.inputs:
        check(args.mode in ARMY, 'use inputs.csv only for RTS runs')
        with args.inputs.open(encoding='utf-8-sig', newline='') as f:
            for entry in csv.DictReader(f):
                if int(entry['seat']) != i:
                    continue
                j = len(result)+1
                kind = kind_of(args.mode, int(args.reverse), i, j)
                check(j == int(entry['serial']) and kind == entry['kind'], 'check --reverse and serials')
                result.append((int(entry['input'])//1000, (int(entry['enqueue'])+999)//1000, kind))
        check(Counter(r[2] for r in result) == Counter({k: args.n for k in RTS}), 'incomplete schedule')
    elif args.mode in ARMY:
        for j in range(3*args.n):
            if args.burst:
                # Ninety-six authorized orders in a single drain window.
                t = 110000 + 18000000*(j//96) + (j%96)*300 + 7*role
            else:
                t = 110000 + 200000*j + (40111*j+13007*role) % 46000
            result.append((t, t+3000, kind_of('rts', int(args.reverse), i, j+1)))
    else:
        # One typed transaction per native update, varying the cutoff.
        # This is a world-indexed functional test, not free-running input.
        for j in range(len(ORDERS)*args.n):
            t = 100000*j + (17389*j+27733*role) % 94000
            result.append((t, t+4000, kind_of(args.mode, int(args.reverse), i, j+1)))
    check(all(0 <= a <= b for a, b, _ in result) and result == sorted(result, key=lambda r: r[1]),
          'input time')
    return result


def unpack(payload, expected, phase, fingerprint, before):
    buf = bytes.fromhex(payload)
    check(92 <= len(buf) <= 6490, 'proposal length')
    magic, version, epoch, ordinal, seat, profile, prior, n = struct.unpack_from('<4sIQII32s32sI', buf)
    check((magic, version, epoch, ordinal, seat, profile.hex(), prior.hex()) ==
          (b'S2C2', 19101, 387, phase, expected, fingerprint, before), 'proposal identity')
    check(n <= 32, 'batch depth')
    pos = 92
    for _ in range(n):
        seq, length = struct.unpack_from('<II', buf, pos)
        pos += 8
        check(pos+length <= len(buf), 'truncated proposal')
        yield seq, buf[pos:pos+length].hex()
        pos += length
    check(pos == len(buf), 'trailing data')


def us(tick, hz):
    return tick*1_000_000//hz


def until(deadline):
    remaining = deadline - time.perf_counter_ns()
    if remaining > 0:
        time.sleep(remaining/1e9)


def emit(processes, what, schedule, items):
    for child, item in zip(processes, items):
        child.stdin.write(f'{what} {schedule} {item}\n'.encode('ascii'))
        child.stdin.flush()
    return receive(processes, what)


def receive(processes, what):
    answer = []
    for p in processes:
        line = p.stdout.readline(16000).decode('ascii').split()
        check(line and line[0] == what, f'expected {what}, see endpoint error log')
        answer.append(line[1:])
    return answer


def qpc(v, i, origin, hz):
    return us(int(v)-origin[i], hz[i])


def run(args, processes):
    plans = [planned(args, seat) for seat in (0, 1)]
    queues = [[v[1] for v in plan] for plan in plans]
    n = len(plans[0])
    rts = args.mode in ARMY
    steps = max(1202 if args.n >= 200 else 1,
                (max(z[-1] for z in queues)+99999)//100000+(4 if args.burst else 2)) if rts else n
    hello = receive(processes, 'HELLO')
    hz = [int(r[0]) for r in hello]
    offers = [bytes.fromhex(row[1]) for row in hello]
    check(all(len(o) == 372 and o[52:84].hex() == args.engine for o in offers), 'wrong image offer')
    check(all(o[116:148].hex() == args.adapter for o in offers), 'wrong fixture executable')
    before = offers[0][308:340].hex()
    check(offers[1][308:340].hex() == before, 'starting state')
    starts = emit(processes, 'O', 0, [o.hex() for o in offers[::-1]])
    origin = [int(r[0]) for r in starts]
    fingerprint = starts[0][2]
    check(token(fingerprint) and starts[1][2] == fingerprint, 'no agreement')
    due = [int(a[1]) for a in starts]
    wall = args.clock == 'wall'
    admissions = [{}, {}]
    changes = [{}, {}]
    deferred = [0, 0]
    full = [[0], [0]]
    phases = [[], []]
    timings = [[], []]
    def step(i, p, stamp, state, queue, manifest):
        world = p//2
        phases[i].append(dict(phase=p, seat=i, epoch=387, clock='paired', profile=fingerprint,
                              coverage='subset', local_qpc=stamp, queue_depth=queue,
                              state=dict(selected_sha256=state, receipt_chain=before),
                              counters=dict(world=world, result=world, mode_ms=world*100, marker_ms=world*100),
                              manifest=manifest))
    for i in (0, 1):
        step(i, 0, origin[i] if wall else 0, before, 0, [])
    t0 = time.perf_counter_ns()
    for p in range(1, steps*2+1):
        scheduled = max(due)
        if wall:
            until(t0+scheduled*1000)
        # The fixture cutoff is frozen before the parent writes either pipe.
        # For movement, keep one source tick per pair on delayed clocks.
        cutoff = scheduled if rts else p*50000
        limits = [bisect.bisect_right(q, cutoff) for q in queues]
        sent = emit(processes, 'P', scheduled, limits)
        leg = args.rtt*500
        extra = 60000 if args.spikes and p % 20 == 0 else 0
        wire = [s[5] for s in sent]
        dropped = bool(args.loss_every and p % args.loss_every == 0)
        if dropped:
            # Suppress both first transmissions. The endpoints must return
            # the complete frozen messages after one retransmission timeout.
            if wall:
                until(time.perf_counter_ns()+40000000)
            repeated = emit(processes, 'T', scheduled+40000, [p, p])
            check([r[0] for r in repeated] == wire, 'payload changed on retry')
            wire = [r[0] for r in repeated]
        retry_us = 40000 if dropped else 0
        if wall:
            until(time.perf_counter_ns()+(leg+extra)*1000)
        voted = emit(processes, 'R', scheduled+retry_us+leg+extra, wire[::-1])
        ballot = hashlib.sha256(b'S2M2' + b''.join(
            struct.pack('<I', len(payload)//2)+bytes.fromhex(payload) for payload in wire)).hexdigest()
        check(voted[0][2] == voted[1][2] == ballot, f'manifest disagreement at {p}')
        if wall:
            until(time.perf_counter_ns()+leg*1000)
        released = scheduled+args.rtt*1000+extra+retry_us
        done = emit(processes, 'C', released, [r[2] for r in voted[::-1]])
        for k, name in enumerate(('selected_state', 'receipt_chain', 'applications'), 4):
            check(done[0][k] == done[1][k], f'{name} differs at phase {p}')
        check(hashlib.sha256(b'S2H2'+bytes.fromhex(ballot+done[0][4])).hexdigest() == done[0][5],
              f'receipt digest disagrees at phase {p}')
        manifest = []
        for i in (0, 1):
            s = sent[i]
            depth = int(s[3])
            check(int(s[2]) <= limits[i], 'producer ran ahead')
            deferred[i] += limits[i] - int(s[2])
            for j, data in unpack(s[5], i, p, fingerprint, before):
                check(j == len(admissions[i])+1 and j <= limits[i], 'transaction sequence')
                raw, queued, kind = plans[i][j-1]
                authority = dict(fixture=True, holder=i)
                if rts:
                    authority['units'] = [i+1, i+3] if args.mode == 'rts' and j % 2 else [i+1]
                    authority['append'] = args.mode == 'rts' and kind != 'HALT' and bool(j//3 % 2)
                else:
                    authority.update(unit=7, lease=19, arena=i, body=82 if args.mode == 'mounted' else 81)
                manifest.append(dict(seat=i, ordinal=j, ticket=j, entity=i+1 if rts else 81, generation=1,
                                     kind=kind, target=101+i if kind == 'ATTACK_UNIT' else 0,
                                     records=data, authority=authority))
                admissions[i][j] = dict(seat=i, serial=j, kind=kind, stimulus_us=raw,
                                        available_us=queued, phase=p, depth=depth,
                                        close_us=qpc(s[1], i, origin, hz) if wall else scheduled,
                                        commit_us=qpc(done[i][1], i, origin, hz) if wall else released)
        before = done[0][5]
        for i in (0, 1):
            s, v, c = sent[i], voted[i], done[i]
            check(int(c[2]) == p and int(c[6]) == len(c)-7, 'commit response')
            due[i] = int(c[3])
            real = qpc(c[1], i, origin, hz)
            stamp = real if wall else released
            if not p%2:
                full[i].append(stamp)
            step(i, p, int(c[1]) if wall else stamp, c[4], int(s[4]), manifest)
            timings[i].append(dict(phase=p, due_us=scheduled, end_us=stamp, post_drain=int(s[4]),
                                   depth_before_close=int(s[3]), awaiting_drain=limits[i]-int(s[2]),
                                   world_index_hold=bisect.bisect_right(queues[i], scheduled)-limits[i],
                                   retries=int(dropped), retry_us=retry_us,
                                   proposal_bytes=len(s[5])//2, vote_bytes=32,
                                   proposal_elapsed_us=us(int(s[1])-int(s[0]), hz[i]),
                                   validation_elapsed_us=us(int(v[1])-int(v[0]), hz[i]),
                                   writer_elapsed_us=us(int(c[1])-int(c[0]), hz[i])))
            for entry in c[7:]:
                seat, j, flag, sample, start, hold, end = map(int, entry.split('/'))
                check(not p%2 and (seat, j) not in changes[i] and j in admissions[seat],
                      'unknown or duplicate commit')
                changes[i][seat, j] = (flag, start, hold, end)
                if seat == i:
                    row = admissions[i][j]
                    check(row['phase'] in (p-1, p), 'late application')
                    row.update(applied_phase=p, witness=flag,
                               applied_us=qpc(sample, i, origin, hz) if wall else stamp,
                               vz_before=start, vz_continued=hold, vz_after=end)
    end = emit(processes, 'F', 0, [before, before])
    check(changes[0] == changes[1] and len(changes[0]) == n*2, 'different effects or loss')
    comparison = paired(*phases)
    check(comparison['outcome'] == 'matched_records', str(comparison))
    return report(args, comparison, steps, end, hz, full, phases, timings, admissions, deferred)

def report(args, comparison, steps, end, hz, full, phases, timings, admissions, deferred):
    profile = 'native selection callback only' if args.mode in ARMY else 'first integrated step versus held control'
    out = dict(fixture='Testing 191 process pair', mode=args.mode, reverse=args.reverse,
               clock=args.clock, path=profile, rtt_ms=args.rtt, spikes=args.spikes,
               engine=args.engine, executable=args.adapter, input_csv=file_sha(args.inputs) if args.inputs else None,
               comparison=comparison, peers=[], groups=[], live_acceptance=False, presented_frame_samples=0,
               source='synthetic', burst=args.burst, loss_every=args.loss_every, native_carrier=False,
               input_schedule='deadline' if args.mode in ARMY else 'one transaction per full world',
               measurement='No physical input, Steam route, native batch clock, calibrated error or frames.',
               uncertainty_us=None, error_rule='Zero only for arithmetic on the specified schedule.')
    for i in (0, 1):
        records = list(admissions[i].values())
        check(all('applied_us' in r for r in records), 'missing delivery')
        with (args.out/f'peer{i}.jsonl').open('xb') as stream:
            for value in phases[i]:
                stream.write(canonical(value)+b'\n')
        for label, table in [('attempts', records), ('phases', timings[i])]:
            with (args.out/f'{label}{i}.csv').open('x', encoding='utf-8', newline='') as f:
                w = csv.DictWriter(f, fieldnames=list(table[0]), lineterminator='\n')
                w.writeheader()
                w.writerows(table)
        stats = dict(zip(METRICS, map(int, end[i]), strict=True))
        stats['retried_proposals'] = sum(e['retries'] for e in timings[i])
        stats['retry_bytes'] = sum(e['retries']*e['proposal_bytes'] for e in timings[i])
        check(stats['enqueued'] == len(records) and stats['commits'] == 2*steps, 'not drained')
        gaps = [b-a for a, b in zip(full[i], full[i][1:])]
        sim = steps*100000
        elapsed = full[i][-1]
        valid = (min(gaps) >= 50000 and max(gaps) <= 150000 and min(sim, elapsed) >= 120000000
                 and 995*elapsed <= sim*1000 <= 1005*elapsed)
        out['peers'].append(dict(seat=i, metrics=stats, qpc_hz=hz[i], blocked_input_opportunities=deferred[i],
                                 elapsed_ms=elapsed/1000, sim_ms=sim/1000, ratio=sim/elapsed,
                                 full_gap_ms=ranks(gaps, 1000), minimum_gap_ms=min(gaps)/1000,
                                 below50=sum(g < 50000 for g in gaps), above150=sum(g > 150000 for g in gaps),
                                 clock_screen=valid, queue={k: ranks(t[k] for t in timings[i]) for k in
                                 ('depth_before_close', 'post_drain', 'awaiting_drain', 'world_index_hold')},
                                 timing={k: ranks(t[k] for t in timings[i]) for k in
                                 ('proposal_bytes', 'proposal_elapsed_us', 'validation_elapsed_us', 'writer_elapsed_us')}))
        for label in sorted({r['kind'] for r in records}):
            if label.endswith(('_HOLD', '_IDLE')):
                continue
            items = [r for r in records if r['kind'] == label]
            times = {key: distribution([r[key]-r['stimulus_us'] for r in items], 1_000_000, 0)
                     for key in ('available_us', 'close_us', 'commit_us', 'applied_us')}
            effect = [r['applied_us']-r['stimulus_us'] if r['witness'] == 1 else None for r in items]
            if args.mode in ARMY:
                reason = 'no path or movement observation in group callback'
            elif label.endswith('_REVERSE'):
                reason = 'no distinct backward movement on first step, see adjacent metrics'
            else:
                reason = 'same response as held control or no requested first step'
            check(min(r['applied_us']-r['stimulus_us'] for r in items) >= 0, 'negative interval')
            details = {}
            if label.endswith('_REVERSE'):
                def velocity(row, name):
                    return struct.unpack('<f', struct.pack('<I', row[name]))[0]
                def negative(row):
                    index = row['serial']-1
                    held = 4 if label.endswith('SUSTAINED_REVERSE') else 2
                    return next((later['applied_us']-row['stimulus_us'] for later in records[index:index+held]
                                 if velocity(later, 'vz_after') < -.01), None)
                detail = [r['applied_us']-r['stimulus_us'] if
                          velocity(r, 'vz_after') < min(velocity(r, 'vz_before'), velocity(r, 'vz_continued'))
                          else None for r in items]
                details['first_deceleration_ms'] = distribution(detail, 1_000_000, 0)
                backward = [negative(r) for r in items]
                details['first_backward_ms'] = distribution(backward, 1_000_000, 0)
                if label == 'MOUNTED_SUSTAINED_REVERSE':
                    # Expose the fifth-step omission control separately.
                    # Never count it as a success in the four-step study.
                    missed = [r for r, t in zip(items, backward) if t is None]
                    details['reverse_hold_control'] = dict(
                        four_step_misses=len(missed),
                        backing_if_held_one_more=sum(
                            velocity(records[r['serial']+3], 'vz_continued') < -.01 for r in missed),
                        moving_before_last_brake=sum(
                            velocity(records[r['serial']+2], 'vz_before') >= .01 for r in missed))
            out['groups'].append(dict(seat=i, kind=label, milestones=times, **details,
                                      first_step_ms=distribution(effect, 1_000_000, 0),
                                      first_step_missing_reason=reason if None in effect else None,
                                      presentation_ms=distribution([None]*len(items), 1_000_000, 0)))
    (args.out/'summary.json').write_text(json.dumps(out, indent=2, allow_nan=False)+'\n', encoding='utf8')
    return out


def execute(args):
    check(0 <= args.loss_every <= 100000, 'retry interval')
    check(not args.burst or (not args.inputs and args.mode == 'rts'), 'burst requires generated RTS orders')
    check(1 <= args.n <= 250 and 0 <= args.rtt <= 300, 'size or RTT')
    check(args.exe.name == 'verify_phase_control191.exe' and args.game.is_dir(), 'isolated fixture paths')
    args.engine = file_sha(args.game/'Empire.Retail.dll')
    check(args.engine in ENGINES, 'engine fingerprint')
    args.adapter = file_sha(args.exe)
    profile = 'stock' if args.engine == sorted(ENGINES)[0] else 'reviewed'
    args.out.mkdir(parents=True, exist_ok=False)
    children, logs = [], []
    try:
        env = dict(os.environ, SHOGUN2_GAME_DIR=str(args.game.resolve()), SHOGUN2_LOCAL_ASSETS='1',
                   SHOGUN2_ISOLATED_BUILD='1', TEMP=str(args.out.resolve()), TMP=str(args.out.resolve()))
        for i in (0, 1):
            logs.append((args.out/f'endpoint{i}.log').open('xb'))
            cmd = [str(args.exe.resolve()), profile, '--endpoint', str(i), str(MODES.index(args.mode)),
                   str(int(args.reverse)), args.clock]
            children.append(subprocess.Popen(cmd, cwd=args.out, env=env, stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE, stderr=logs[-1], creationflags=subprocess.CREATE_NO_WINDOW))
        result = run(args, children)
        for child in children:
            check(child.wait(timeout=10) == 0, 'fixture exit')
        return result
    finally:
        for child in children:
            if child.poll() is None:
                child.terminate()
                child.wait(timeout=10)
            child.stdout.close()
            child.stdin.close()
        for f in logs:
            f.close()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe', type=Path)
    ap.add_argument('game', type=Path, help='Preserved fixture directory, never the installed game')
    ap.add_argument('out', type=Path, help='New isolated directory')
    ap.add_argument('--mode', choices=MODES, default='rts')
    ap.add_argument('--clock', choices=('virtual', 'wall'), default='virtual')
    ap.add_argument('--rtt', type=int, default=40, help='Imposed total milliseconds across two pipe delays')
    ap.add_argument('--n', type=int, default=201, help='Attempts per issuing player per class')
    ap.add_argument('--inputs', type=Path, help='Reuse only the lab input and enqueue timing schedule')
    ap.add_argument('--reverse', action='store_true')
    ap.add_argument('--spikes', action='store_true')
    ap.add_argument('--burst', action='store_true', help='Group up to 96 orders per seat inside a cutoff')
    ap.add_argument('--loss-every', type=int, default=0, help='Drop both outbound proposals every Nth phase')
    args = ap.parse_args()
    result = execute(args)
    print('PASS paired subset only.', result['comparison'])
    for peer in result['peers']:
        print('seat', peer['seat'], 'clock', peer['ratio'], 'gaps', peer['below50'], peer['above150'])
    for g in result['groups']:
        print(g['seat'], g['kind'], 'delivery p95', g['milestones']['applied_us']['p95_ms'],
              'first step p95', g['first_step_ms']['p95_ms'])


if __name__ == '__main__':
    main()
