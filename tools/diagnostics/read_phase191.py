"""Decode an explicit copy of the opt-in Testing 191 section. Offline only.

No game calls. A QPC captured at WM_INPUT receipt is a local delivery time.
A sampled keyboard or pad level is weaker still. These streams alone cannot
identify a valid RTS target, the first authoritative effect or a display.
"""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import struct

from phase_records191 import check, token

HEADER = struct.Struct('<8I2Q4I64s64s16I')
EVENT = struct.Struct('<8IQ10I32s')
CAP = (32768, 98304)
SIZE = HEADER.size + sum(CAP) * EVENT.size
KINDS = ('- Raw Window Poll Begin Reader Fault Append Backpressure Packet Record '
         'Accepted Travel Intent Integrated EntryRejected End Focus Unpacked ReaderEnd '
         'PoseQueue Attempt Refused Queue RtsQueue Controller MotionContext KeySample').split()
INPUTS = {'Raw', 'Window', 'Controller', 'KeySample'}
PAYLOADS = {'Append', 'Packet', 'Record', 'Unpacked', 'Queue', 'RtsQueue'}
UNKNOWN = 2**32 - 1


def header(raw):
    check(len(raw) >= HEADER.size, 'short header')
    x = HEADER.unpack_from(raw)
    check(x[:6] == (0x54393150, 19101, 256, 112, *CAP), 'wrong capture format')
    check(x[6] in (1, 2) and x[7] and 0 < x[8] <= 10**12 and x[9], 'capture identity')
    check(x[16] in (0, 1) and not any(x[17:]), 'unknown extension')
    check(x[12] == sum(max(n-cap, 0) for n, cap in zip(x[10:12], CAP)), 'unstable reservations')
    hashes = [d.decode('ascii') for d in x[14:16]]
    check(all(token(d) for d in hashes), 'invalid profile')
    return dict(schema=x[1], decision='observe' if x[6] == 1 else 'no_carrier',
                pid=x[7], frequency=x[8], opened=x[9], input_count=x[10], stage_count=x[11],
                overruns=x[12], faults=x[13], engine=hashes[0], adapter=hashes[1],
                source='synthetic' if x[16] else 'observer', active_phases=False)


def decode(raw):
    check(len(raw) == SIZE, 'wrong section size')
    h = header(raw)
    result = [[], []]
    offset = HEADER.size
    for lane, capacity in enumerate(CAP):
        count = min(capacity, h['stage_count' if lane else 'input_count'])
        for ticket in range(1, count + 1):
            x = EVENT.unpack_from(raw, offset + (ticket-1) * EVENT.size)
            check(x[0] == ticket, f'unpublished or missing ticket {lane}/{ticket}')
            check(0 < x[1] < len(KINDS), 'invalid sample type')
            t = KINDS[x[1]]
            check((t in INPUTS) == (lane == 0), 'event lane')
            check(x[2] and x[4] <= 1 and x[5] and x[6] and x[7], 'foreign sample')
            check(x[8] >= h['opened'] or (not x[8] and h['faults']), 'timestamp before observer')
            if t in ('Raw', 'Window'):
                check(1 <= x[9] <= 16 and x[10] <= 1 and x[11] <= 1, 'button edge')
            row = dict(ticket=ticket, type=t, epoch=x[2], tick=x[3], seat=x[4], cohort=x[5],
                       build=x[6], thread=x[7], qpc=x[8], data=list(x[9:19]))
            if t in PAYLOADS:
                check(any(x[-1]) or h['faults'], 'missing BCQ digest')
                row['sha256'] = x[-1].hex()
            else:
                check(not any(x[-1]), 'unexpected payload digest')
            result[lane].append(row)
        offset += capacity * EVENT.size
    return h, *result


def read_trace(path):
    with Path(path).open('rb') as f:
        return decode(f.read(SIZE + 1))


def ranks(values, divisor=1):
    a = sorted(values)
    def rank(p):
        if not a:
            return None
        v = a[(p*len(a)-1)//100]
        return round(v / divisor, 6) if divisor != 1 else v
    return dict(n=len(a), p50=rank(50), p95=rank(95), p99=rank(99), maximum=rank(100))


def group(rows):
    result = defaultdict(list)
    for r in rows:
        result[(r['epoch'], r['cohort'], r['build'], r['seat'])].append(r)
    return result


def summarize(decoded):
    header_info, inputs, stages = decoded
    per_scope = group(inputs)
    hz = header_info['frequency']
    report = []
    for key, rows in group(stages).items():
        events = Counter(r['type'] for r in rows)
        packets = defaultdict(list)
        sent = {}
        seen = set()
        ages = defaultdict(list)
        local = defaultdict(list)
        unpack_ms = []
        duplicates = unmatched = 0
        native = []
        travel = defaultdict(list)
        drops = Counter()
        for row in rows:
            t = row['type']
            v = row['data']
            when = row['qpc']
            if t == 'Reader':
                native.append(row)
            elif t == 'Travel':
                travel[v[0]].append(v[1])
            elif t == 'PoseQueue':
                # A timed movement with a distinct source tick replaces the
                # oldest step on a full legacy queue. Do not infer a lost
                # tap just from a same-tick aim change or a release.
                if v[4] == 6 and v[1] > v[5] and v[7] & 0x3f and not v[9]:
                    drops[v[0]] += 1
            elif t == 'Unpacked':
                packets[(v[0], v[1], row['sha256'])].append(when)
            elif t == 'Packet':
                prior = packets.pop((v[1], v[2], row['sha256']), [])
                if len(prior) == 1 and prior[0] <= when:
                    unpack_ms.append(when - prior[0])
                else:
                    unmatched += 1
            elif t == 'Append':
                name = (v[0], v[1], v[2], v[3], v[4], v[9], row['sha256'])
                check(name not in sent, 'duplicate successful append')
                sent[name] = when
            elif t == 'Record' and v[4] == 0x53325042 and v[5] and v[0] != UNKNOWN:
                name = (v[0], v[5], v[6], v[7], v[8], v[9], row['sha256'])
                if name in seen:
                    duplicates += 1
                    continue
                seen.add(name)
                stream = f'slot{v[0]}/kind{v[5]}'
                if row['tick'] >= v[6]:
                    ages[stream].append(row['tick'] - v[6])
                if name in sent and when >= sent[name]:
                    local[stream].append(when - sent[name])
        def sample(field):
            return ranks(r['data'][field] for r in native if r['data'][field] != UNKNOWN)
        diff = (r['data'][4] - r['data'][5] for r in native
                if UNKNOWN not in r['data'][4:6])
        receipt_gaps = [b['qpc'] - a['qpc'] for a, b in zip(native, native[1:])]
        report.append(dict(epoch=key[0], cohort=key[1], build=key[2], local_seat=key[3],
                           inputs=Counter(r['type'] for r in per_scope[key]), events=events,
                           observed_stage_bytes=sample(2), local_queue_bytes=sample(1),
                           unhandled=sample(3), lead_limit=sample(6), sent_minus_consumed=ranks(diff),
                           sampled_travel_depth={s: ranks(v) for s, v in travel.items()},
                           possible_evictions=drops,
                           source_to_record_ticks={s: ranks(v) for s, v in ages.items()},
                           local_append_to_record_ms={s: ranks(v, hz/1000) for s, v in local.items()},
                           reader_gaps_ms=ranks(receipt_gaps, hz/1000),
                           unpack_to_packet_ms=ranks(unpack_ms, hz/1000),
                           ambiguous_or_unmatched_unpacks=unmatched, repeated_records=duplicates,
                           append_without_echo_in_window=len(set(sent) - seen)))
    return dict(header=header_info, scopes=report, eligible_for_review=False,
                limitation='Native reader samples only. Check unknowns, drops, attribution and display separately.')


def extract(decoded, target):
    h, ledger, stages = decoded
    target.mkdir(parents=True, exist_ok=False)
    for name, values in [('ledger', ledger), ('stages', stages)]:
        with (target/(name+'.jsonl')).open('x', encoding='utf8', newline='\n') as out:
            for item in values:
                out.write(json.dumps(item, separators=(',', ':'))+'\n')
    (target/'observer.json').write_text(json.dumps(h, indent=2)+'\n', encoding='utf8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('copy', type=Path)
    parser.add_argument('--extract', type=Path, help='New directory for private ledger and numeric samples')
    args = parser.parse_args()
    try:
        decoded = read_trace(args.copy)
        report = summarize(decoded)
        if args.extract:
            extract(decoded, args.extract)
        print(json.dumps(report, indent=2, allow_nan=False))
    except (ValueError, OSError, TypeError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
