"""Integer-only canonical phase records for paired offline analysis.

The evidence writer owns completeness. This module never upgrades a subset
to whole-world evidence. Local QPC stamps are validated independently.
"""
import hashlib
import itertools
import json
from pathlib import Path
import re

DOMAINS = {
    'rng', 'ownership', 'pending', 'routes', 'formations', 'combat', 'events',
    'actors', 'visibility', 'projectiles', 'timers', 'midpoints', 'ai', 'grid',
    'contacts', 'fatigue', 'morale', 'ammunition', 'animation', 'native_checksum',
}
WIDTH = 16 * 1024 * 1024
LIMIT = 2**63 - 1


def check(condition, reason):
    if not condition:
        raise ValueError(reason)


def uint(x, minimum=0, maximum=LIMIT):
    return type(x) is int and minimum <= x <= maximum


def token(value):
    return isinstance(value, str) and re.fullmatch('[0-9a-f]{64}', value) and int(value, 16) != 0


def unique(pairs):
    result = {}
    for k, v in pairs:
        check(k not in result, 'duplicate object member ' + k)
        result[k] = v
    return result


def invalid_number(value):
    raise ValueError('store canonical integers or explicit bit strings, got ' + value)


def load(line):
    return json.loads(line, object_pairs_hook=unique, parse_float=invalid_number,
                      parse_constant=invalid_number)


def read(path):
    with Path(path).open('rb') as source:
        text = source.read(WIDTH + 1)
    check(len(text) <= WIDTH, 'oversized metadata')
    return load(text.decode('utf-8-sig'))


def rows(path):
    with Path(path).open('rb') as source:
        for number in itertools.count(1):
            line = source.readline(WIDTH + 1)
            if not line:
                break
            check(len(line) <= WIDTH, 'oversized row ' + str(number))
            obj = load(line.decode('utf-8-sig' if number == 1 else 'utf-8'))
            check(isinstance(obj, dict), 'object expected at row ' + str(number))
            yield obj


def canonical(data):
    return json.dumps(data, sort_keys=True, ensure_ascii=True, separators=(',', ':'),
                      allow_nan=False).encode('ascii')


def digest(data):
    return hashlib.sha256(canonical(data)).hexdigest()


def first(a, b, prefix=''):
    if type(a) is not type(b):
        return prefix
    if isinstance(a, dict):
        for key in sorted(a.keys() | b.keys()):
            name = f'{prefix}.{key}' if prefix else key
            if key not in a or key not in b:
                return name
            found = first(a[key], b[key], name)
            if found is not None:
                return found
    elif isinstance(a, list):
        for index, (x, y) in enumerate(zip(a, b)):
            found = first(x, y, f'{prefix}[{index}]')
            if found is not None:
                return found
        if len(a) != len(b):
            return prefix + '.length'
    elif a != b:
        return prefix
    return None


def bcq(text):
    check(isinstance(text, str) and 14 <= len(text) <= 2 * 6141
          and len(text) % 2 == 0 and re.fullmatch('[0-9a-f]+', text), 'BCQ encoding')
    data = bytes.fromhex(text)
    offset = 0
    while offset < len(data):
        n = int.from_bytes(data[offset:offset+2], 'little')
        check(7 <= n <= len(data) - offset, 'truncated BCQ')
        offset += n
    return data


def transaction(item):
    check(isinstance(item, dict) and uint(item['seat'], 0, 1)
          and uint(item['ordinal'], 1) and uint(item['ticket']), 'transaction identity')
    bcq(item['records'])
    check(isinstance(item['authority'], dict) and item['authority'], 'missing authority')
    check(isinstance(item['kind'], str) and item['kind'] and uint(item['entity'])
          and uint(item['generation'], 1), 'entity binding')
    if item['kind'] == 'ATTACK_UNIT':
        check(uint(item['target']) and item['target'] != item['entity'], 'attack target')


def validate(row, seat, p, previous):
    check(uint(row['seat'], seat, seat) and uint(row['phase'], p, p), f'expected seat {seat}, phase {p}')
    check(uint(row['local_qpc'], previous + 1) and uint(row['epoch'], 1, 2**64-1), 'local stamp or epoch')
    check(token(row['profile']) and row['clock'] in ('native', 'paired'), 'clock or profile')
    check(row['coverage'] in ('subset', 'declared_complete'), 'coverage')
    check(isinstance(row['manifest'], list) and len(row['manifest']) <= 4096 and
          (p or not row['manifest']), 'invalid ordered manifest')
    check(isinstance(row['state'], dict) and row['state'], 'missing state')
    check(isinstance(row['counters'], dict), 'missing world counters')
    for item in row['manifest']:
        transaction(item)


def paired(a, b, visit=None):
    """Stream both complete sequences and stop at the earliest differing field."""
    prior = [-1, -1]
    identity = None
    n = orders = 0
    ordinal = [0, 0]
    chain = '0' * 64
    for p, pair in enumerate(itertools.zip_longest(a, b)):
        left, right = pair
        for i, row in enumerate(pair):
            if row is None:
                return mismatch(p, 'missing_peer_' + str(i))
            validate(row, i, p, prior[i])
            prior[i] = row['local_qpc']
        for k in ('epoch', 'profile', 'clock', 'coverage', 'counters', 'manifest', 'state'):
            key = first(left[k], right[k], k)
            if key is not None:
                return mismatch(p, key)
        here = tuple(left[k] for k in ('epoch', 'profile', 'clock', 'coverage'))
        if identity is None:
            identity = here
        check(identity == here, 'session changed at phase ' + str(p))
        world = p // 2 if left['clock'] == 'paired' else p
        expected = dict(world=world, result=world, mode_ms=100 * world, marker_ms=100 * world)
        issue = first(expected, left['counters'], 'counters')
        check(issue is None, f'both clocks wrong at {p}, field {issue}')
        state = left['state']
        if left['coverage'] == 'declared_complete':
            missing = DOMAINS - state.keys()
            check(not missing and all(state[k] is not None for k in DOMAINS),
                  'incomplete world declaration ' + ', '.join(sorted(missing)))
        for item in left['manifest']:
            i = item['seat']
            ordinal[i] += 1
            check(item['ordinal'] == ordinal[i], f'missing or repeated transaction at {p}')
            orders += 1
        state_sha = digest(state)
        batch_sha = digest(left['manifest'])
        chain = digest([chain, p, *identity, left['counters'], batch_sha, state_sha])
        if visit is not None:
            visit(left, right, state_sha, batch_sha)
        n += 1
    check(n >= 2 and (identity[2] == 'native' or n % 2 == 1), 'incomplete final world step')
    return dict(outcome='matched_records', phases=n-1, transactions=orders, epoch=identity[0],
                profile=identity[1], clock=identity[2], coverage=identity[3],
                first_difference=None, chain=chain, live_acceptance=False)


def mismatch(p, key):
    return dict(outcome='phase_difference', phases_compared=p,
                first_difference={'phase': p, 'field': key}, live_acceptance=False)
