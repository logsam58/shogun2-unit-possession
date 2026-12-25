"""Offline only. No trace is taken from a game or a connected device."""
import copy
import json
import mmap
import os
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'/'diagnostics'))
import copy_phase191
import example_phase191 as demo
import inspect_coop189
import phase_capture191 as capture
import phase_records191 as records
import read_phase191 as observer


class TraceTests(unittest.TestCase):
    def section(self):
        value = bytearray(observer.SIZE)
        observer.HEADER.pack_into(value, 0, 0x54393150, 19101, 256, 112, *observer.CAP,
                                  2, os.getpid(), 10**7, 77, 1, 0, 0, 0, b'a'*64, b'b'*64, 1, *([0]*15))
        observer.EVENT.pack_into(value, 256, 1, 1, 1, 7, 0, 9, 8, 7, 105, 5, 1,
                                 *([0]*8), bytes(32))
        return value

    def test_failed_and_unqueued_trace(self):
        b = self.section()
        header, inputs, stages = observer.decode(b)
        self.assertEqual(header['source'], 'synthetic')
        self.assertEqual(inputs[0]['qpc'], 105)
        self.assertFalse(stages)
        for offset in (0, 4, 12, 52, 56, 256, 260, 272, 296):
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                change = bytearray(b)
                struct.pack_into('<I', change, offset, 7777)
                observer.decode(change)
        with self.assertRaises(ValueError):
            observer.decode(b[:-1])

    @unittest.skipUnless(os.name == 'nt', 'uses its own Windows file mapping')
    def test_read_only_mapping(self):
        b = self.section()
        with tempfile.TemporaryDirectory() as temp:
            target = Path(temp)/'copy.bin'
            name = 'Local\\Shogun2Testing191-' + str(os.getpid())
            with mmap.mmap(-1, len(b), tagname=name) as own:
                own[:] = b
                self.assertEqual(copy_phase191.copy(os.getpid(), target)['source'], 'synthetic')
                self.assertEqual(target.read_bytes(), bytes(b))
                with self.assertRaises(FileExistsError):
                    copy_phase191.copy(os.getpid(), target)

    def test_replay_no_pooling(self):
        summary = inspect_coop189.Delivery191()
        def add(seat, tick, source, serial, cohort=66):
            summary.ticks = tick
            words = [12, seat, seat+100, cohort, serial, source, 1, 2, 3, 4, 0, 0, 0, 32]
            summary.frame(struct.pack('<H4sB', 77, b'S2PB', 0) +
                          b''.join(struct.pack('<BI', 4, n) for n in words))
        for j in range(3):
            add(0, 15, 3+j, j+1)
            add(1, 15, 9+j, j+1)
        for j in range(3):
            add(0, 21, 9+j, j+4)
        add(1, 21, 3, 4, cohort=99)
        add(0, 22, 11, 7)
        summary.digests = summary.ticks
        paired = summary.report()['delivery191']['paired_pose']
        self.assertEqual(paired['difference_counts'], {6: 3})
        self.assertEqual(paired['three_each_counts'], {6: 1})

    def test_rank_191(self):
        samples = [98_999] * 191 + [110_000] * 10
        def screen():
            return capture.distribution(samples, 1_000_000, 1000)
        self.assertEqual(screen()['p95_rank'], 191)
        self.assertTrue(screen()['guarded'])
        samples[0] = 99_000
        self.assertFalse(screen()['guarded'])
        samples[:] = [1]*190 + [None]*11
        self.assertIsNone(screen()['p95_ms'])
        self.assertFalse(screen()['guarded'])


class StudyTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.root = self.base/'input'
        demo.make(self.root, n=2, short=True)

    def change(self, file, operation, seat=0):
        f = self.root/str(seat)/(file+'.jsonl')
        values = list(records.rows(f))
        operation(values)
        with f.open('wb') as out:
            for item in values:
                out.write(records.canonical(item)+b'\n')

    def test_local_clocks_only(self):
        meta, data, report = capture.evaluate(self.root)
        self.assertEqual(meta['schema'], 1)
        self.assertEqual(meta['source'], 'synthetic')
        self.assertFalse(report['eligible_for_review'])
        for r in report['groups']:
            self.assertEqual((r['effect']['p95_ms'], r['visible']['p95_ms']), (24., 39.))
        self.assertEqual(len(data['attempts']), 12)
        self.assertTrue(all(c['ratio'] == 1 and not c['clock_pass'] for c in report['clock']))
        capture.save(self.root, self.base/'result')
        with self.assertRaises(FileExistsError):
            capture.save(self.root, self.base/'result')

    def test_possession_separate_clock(self):
        d = self.base/'possession'
        demo.make(d, 'possession', 'native', 1, True)
        meta, data, report = capture.evaluate(d)
        self.assertEqual(meta['period_us'], 100000)
        self.assertNotEqual(meta['schema'], 1)
        self.assertEqual(len(report['groups']), 16)
        self.assertEqual(len(data['events']), 16)

    def test_missing_frame(self):
        self.change('frames', lambda x: x[4]['visible'].clear())
        _, data, report = capture.evaluate(self.root)
        self.assertEqual(data['losses'][0][-2:], ('no_frame', 'unexplained'))
        self.assertIsNone(report['groups'][0]['visible']['p95_ms'])
        self.assertEqual(report['groups'][0]['effect']['missing'], 0)

    def test_superseded(self):
        self.change('classify', lambda x: x[0].update(loss='superseded'))
        self.change('effects', lambda x: x.pop(0))
        self.change('frames', lambda x: x[4]['visible'].clear())
        _, data, report = capture.evaluate(self.root)
        self.assertEqual(len(data['attempts']), 12)
        self.assertEqual(data['losses'][0][-2:], ('no_effect', 'superseded'))
        self.assertEqual(report['groups'][0]['effect']['missing'], 1)

    def test_not_queued(self):
        self.change('effects', lambda x: x.pop())
        self.change('frames', lambda x: [r['visible'].clear() for r in x if r['visible']
                                         and r['visible'][0]['ticket'] == 6])
        for seat in (0, 1):
            self.change('steps', lambda x: [r['manifest'].pop(0) for r in x if r['manifest']
                                            and r['manifest'][0]['ticket'] == 6], seat)
        _, data, _ = capture.evaluate(self.root)
        self.assertEqual(data['losses'][0][-2:], ('unadmitted', 'unexplained'))

    def test_bad_inputs(self):
        for file, op in [
            ('classify', lambda v: v.pop()),
            ('classify', lambda v: v[1].update(ticket=1)),
            ('classify', lambda v: v[-1].update(reason='slow')),
            ('ledger', lambda v: v.pop()),
            ('effects', lambda v: v[2].update(target=7)),
            ('effects', lambda v: v[2].update(target_generation=20)),
            ('classify', lambda v: v[2].update(target_generation=20)),
            ('frames', lambda v: next(k for f in v for k in f['visible'] if k['ticket'] == 3).update(
                target_generation=20)),
            ('effects', lambda v: v[0].update(after=[0, -8])),
            ('effects', lambda v: v[1].update(after=[0, 11])),
            ('effects', lambda v: v[0].update(authoritative=False)),
            ('effects', lambda v: v[0].update(effect_qpc=0)),
            ('effects', lambda v: v[0].update(state_at_close='a'*64)),
            ('effects', lambda v: v.append(v[0])),
            ('frames', lambda v: v[4].update(presented=False)),
            ('frames', lambda v: v[4]['visible'][0].update(entity=111)),
            ('frames', lambda v: v[4].update(frame_id=4)),
            ('frames', lambda v: v[4].update(present_qpc=1)),
            ('steps', lambda v: v.pop()),
            ('steps', lambda v: v[1].update(seat=1)),
            ('steps', lambda v: v[1]['manifest'][0].update(records='ff0022')),
        ]:
            with self.subTest(file=file):
                path = self.root/'0'/(file+'.jsonl')
                before = path.read_bytes()
                self.change(file, op)
                with self.assertRaises(ValueError):
                    capture.evaluate(self.root)
                path.write_bytes(before)

    def test_first_difference(self):
        left, right = (list(records.rows(self.root/str(i)/'steps.jsonl')) for i in range(2))
        for name in sorted(records.DOMAINS):
            with self.subTest(field=name):
                b = copy.deepcopy(right)
                b[3]['state'][name][0] += 1
                b[4]['state']['rng'][0] += 1
                self.assertEqual(records.paired(left, b)['first_difference'],
                                 dict(phase=3, field='state.'+name+'[0]'))
        changed = copy.deepcopy(right)
        changed[1]['manifest'].reverse()
        self.assertTrue(records.paired(left, changed)['first_difference']['field'].startswith('manifest[0]'))
        self.assertEqual(records.paired(left, right[:-1])['first_difference']['field'], 'missing_peer_1')
        for values in (left, right):
            values[1]['counters']['world'] = 1
        with self.assertRaisesRegex(ValueError, 'both clocks wrong'):
            records.paired(left, right)

    def test_shared_wrong_command(self):
        for seat in (0, 1):
            self.change('steps', lambda x: x[1]['manifest'][0].update(records='07005445535500'), seat)
        with self.assertRaisesRegex(ValueError, 'independent order'):
            capture.evaluate(self.root)

    def test_declarations(self):
        path = self.root/'run.json'
        info = records.read(path)
        info['proof']['verified_visible'] = ''
        path.write_text(json.dumps(info), encoding='utf8')
        self.assertFalse(capture.evaluate(self.root)[0]['verified_visible'])
        info['peers'][1]['engine'] = sorted(capture.ENGINES)[1]
        path.write_text(json.dumps(info), encoding='utf8')
        with self.assertRaisesRegex(ValueError, 'mixed configurations'):
            capture.evaluate(self.root)
        for row in ('{"rng":0,"rng":1}', '{"rng":NaN}', '{"clock":5.3}'):
            with self.assertRaises(ValueError):
                records.load(row)
